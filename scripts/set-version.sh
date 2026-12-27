#!/usr/bin/env bash
# scripts/set-version.sh - keep every Paddlefish version location in sync.
#
# CMakeLists.txt is the single source of truth:
#
#     project(paddlefish ... VERSION x.y.z ...)
#
# Everything else follows it:
#
#     packaging/arch/PKGBUILD        pkgver=
#     packaging/rpm/paddlefish.spec  Version: and the top %changelog entry
#     debian/changelog               the top stanza
#     debian/control                 runtime package name (follows the soname)
#     freebsd/Makefile               PORTVERSION=
#     freebsd/pkg-plist              license directory and soname
#     CHANGELOG.md                   must carry an "## [x.y.z]" section
#
# The Windows packaging files are configure_file templates
# (packaging/windows/*.in) generated from CMakeLists.txt at configure time,
# so they hold no version of their own.
#
# Usage:
#   scripts/set-version.sh <x.y.z> [-m "summary"]   bump every location
#   scripts/set-version.sh --check                  fail if any location
#                                                  differs from CMakeLists.txt
#   scripts/set-version.sh --selftest               run a bump in a temporary
#                                                  copy of the repository
#
# The FreeBSD port's GH_TAGNAME and distinfo are deliberately not touched:
# they must point at the published release tag, which does not exist yet when
# the version is bumped. Update them once the tag is pushed.
set -euo pipefail

root="${PADDLEFISH_ROOT:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"

die() {
    echo "set-version.sh: error: $*" >&2
    exit 1
}

note() {
    echo "set-version.sh: $*"
}

usage() {
    sed -n '2,30p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
}

current_version() {
    sed -n 's/^[[:space:]]*VERSION \([0-9][0-9.]*\)$/\1/p' \
        "$root/CMakeLists.txt" | head -n 1
}

valid_version() {
    [[ "$1" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
}

# sed_inplace <file> <sed expressions...>
sed_inplace() {
    local file="$1"
    shift
    local tmp
    tmp="$(mktemp)"
    sed "$@" "$file" > "$tmp"
    mv "$tmp" "$file"
}

# insert_after_line <file> <line-number> <content>
insert_after_line() {
    local file="$1" line="$2" content="$3"
    local tmp
    tmp="$(mktemp)"
    awk -v n="$line" -v c="$content" \
        'NR == n { print; print c; next } { print }' "$file" > "$tmp"
    mv "$tmp" "$file"
}

# insert_at_top <file> <content>
# The content is followed by a blank line, as stanzas are separated by one.
insert_at_top() {
    local file="$1" content="$2"
    local tmp
    tmp="$(mktemp)"
    { printf '%s\n\n' "$content"; cat "$file"; } > "$tmp"
    mv "$tmp" "$file"
}

# Fails and prints every location that does not carry the CMakeLists.txt
# version.
check() {
    local v got rc=0
    v="$(current_version)"
    [ -n "$v" ] || die "cannot read the version from $root/CMakeLists.txt"

    got="$(sed -n 's/^pkgver=\(.*\)$/\1/p' \
        "$root/packaging/arch/PKGBUILD" | head -n 1)"
    [ "$got" = "$v" ] || {
        echo "drift: packaging/arch/PKGBUILD pkgver=$got (expected $v)"
        rc=1
    }

    got="$(sed -n 's/^Version:[[:space:]]*\(.*\)$/\1/p' \
        "$root/packaging/rpm/paddlefish.spec" | head -n 1)"
    [ "$got" = "$v" ] || {
        echo "drift: packaging/rpm/paddlefish.spec Version: $got (expected $v)"
        rc=1
    }

    got="$(sed -n 's/^\* .* - \([0-9][0-9.]*-[0-9]*\)$/\1/p' \
        "$root/packaging/rpm/paddlefish.spec" | head -n 1)"
    [ "${got%%-*}" = "$v" ] || {
        echo "drift: packaging/rpm/paddlefish.spec %changelog top entry" \
             "$got (expected $v-*)"
        rc=1
    }

    got="$(sed -n 's/^paddlefish (\([^)]*\)).*/\1/p' \
        "$root/debian/changelog" | head -n 1)"
    [ "${got%%-*}" = "$v" ] || {
        echo "drift: debian/changelog top entry $got (expected $v-*)"
        rc=1
    }

    got="$(sed -n 's/^PORTVERSION=[[:space:]]*\(.*\)$/\1/p' \
        "$root/freebsd/Makefile" | head -n 1)"
    [ "$got" = "$v" ] || {
        echo "drift: freebsd/Makefile PORTVERSION=$got (expected $v)"
        rc=1
    }

    got="$(grep -o 'paddlefish-[0-9][0-9.]*' "$root/freebsd/pkg-plist" \
        | sort -u | tr '\n' ' ')"
    [ "$got" = "paddlefish-$v " ] || {
        echo "drift: freebsd/pkg-plist license directory(s):$got" \
             "(expected paddlefish-$v)"
        rc=1
    }

    # Only the fully versioned file name carries the release version.
    got="$(grep -o 'libpaddlefish\.so\.[0-9][0-9]*\.[0-9][0-9]*\.[0-9][0-9]*' \
        "$root/freebsd/pkg-plist" | sort -u | tr '\n' ' ')"
    [ "$got" = "libpaddlefish.so.$v " ] || {
        echo "drift: freebsd/pkg-plist soname(s):$got (expected .so.$v)"
        rc=1
    }

    # The runtime symlink carries only the major version, so a major bump
    # must move it as well.
    got="$(grep -o 'libpaddlefish\.so\.[0-9][0-9]*$' \
        "$root/freebsd/pkg-plist" | sort -u | tr '\n' ' ')"
    [ "$got" = "libpaddlefish.so.${v%%.*} " ] || {
        echo "drift: freebsd/pkg-plist major soname:$got" \
             "(expected libpaddlefish.so.${v%%.*})"
        rc=1
    }

    # The Debian runtime package name and its install file carry the
    # soname as well.
    got="$(grep -o '^Package: libpaddlefish[0-9][0-9]*$' "$root/debian/control" \
        | sed 's/^Package: //' | tr '\n' ' ')"
    [ "$got" = "libpaddlefish${v%%.*} " ] || {
        echo "drift: debian/control runtime package:$got" \
             "(expected libpaddlefish${v%%.*})"
        rc=1
    }
    [ -f "$root/debian/libpaddlefish${v%%.*}.install" ] || {
        echo "drift: debian/libpaddlefish${v%%.*}.install is missing"
        rc=1
    }

    grep -q "^## \[$v\]" "$root/CHANGELOG.md" || {
        echo "drift: CHANGELOG.md has no '## [$v]' section"
        rc=1
    }

    # The generated package version file must keep tracking the project
    # version; a bump must never replace it with a literal.
    grep -q '^[[:space:]]*VERSION \${PROJECT_VERSION}$' "$root/CMakeLists.txt" || {
        echo "drift: CMakeLists.txt version file no longer uses" \
             "\${PROJECT_VERSION}"
        rc=1
    }

    [ "$rc" -eq 0 ] || return 1
    note "all version locations match CMakeLists.txt ($v)"
}

# bump <x.y.z> <summary>
bump() {
    local new="$1" msg="$2" old oldmajor newmajor line
    valid_version "$new" || die "version must look like X.Y.Z (got '$new')"
    old="$(current_version)"
    [ -n "$old" ] || die "cannot read the version from $root/CMakeLists.txt"
    [ "$new" != "$old" ] || die "already at $new"
    oldmajor="${old%%.*}"
    newmajor="${new%%.*}"
    grep -q "^## \[$new\]" "$root/CHANGELOG.md" \
        || die "CHANGELOG.md has no '## [$new]' section; write it first"
    case "$msg" in
        *$'\n'*) die "the summary must be a single line" ;;
    esac

    sed_inplace "$root/CMakeLists.txt" \
        "s/^\([[:space:]]*VERSION \)[0-9][0-9.]*$/\1$new/"
    sed_inplace "$root/packaging/arch/PKGBUILD" "s/^pkgver=.*/pkgver=$new/"
    sed_inplace "$root/packaging/rpm/paddlefish.spec" \
        "s/^\(Version:[[:space:]]*\).*/\1$new/"
    sed_inplace "$root/freebsd/Makefile" \
        "s/^\(PORTVERSION=[[:space:]]*\).*/\1$new/"
    sed_inplace "$root/freebsd/pkg-plist" \
        -e "s/paddlefish-[0-9][0-9.]*/paddlefish-$new/g" \
        -e "s/libpaddlefish\.so\.[0-9][0-9]*\.[0-9][0-9]*\.[0-9][0-9]*/libpaddlefish.so.$new/g" \
        -e "s/\(libpaddlefish\.so\.\)[0-9][0-9]*$/\1${new%%.*}/"

    # The Debian runtime package name carries the soname, so it moves only
    # on a major bump, together with its .install file.
    sed_inplace "$root/debian/control" \
        "s/libpaddlefish[0-9][0-9]*/libpaddlefish$newmajor/g"
    if [ "$oldmajor" != "$newmajor" ] &&
        [ -f "$root/debian/libpaddlefish$oldmajor.install" ]; then
        mv "$root/debian/libpaddlefish$oldmajor.install" \
           "$root/debian/libpaddlefish$newmajor.install"
    fi

    # Debian changelog: prepend a stanza with an RFC 5322 date. `date -R`
    # always yields the correct weekday, which lintian checks.
    insert_at_top "$root/debian/changelog" \
        "$(printf 'paddlefish (%s-1) unstable; urgency=medium\n\n  * %s\n\n -- Luis Peñaranda <luis.penaranda@gmx.com>  %s\n' \
        "$new" "$msg" "$(date -R)")"

    # RPM spec: add a %changelog entry right after the %changelog marker.
    line="$(grep -n '^%changelog' "$root/packaging/rpm/paddlefish.spec" \
        | head -n 1 | cut -d: -f1)"
    [ -n "$line" ] || die "no %changelog in packaging/rpm/paddlefish.spec"
    insert_after_line "$root/packaging/rpm/paddlefish.spec" "$line" \
        "$(printf '* %s Luis Peñaranda <luis.penaranda@gmx.com> - %s-1\n- %s' \
        "$(date '+%a %b %d %Y')" "$new" "$msg")"

    check || die "the bump left inconsistent version locations"
    note "bumped $old -> $new"
    note "freebsd/Makefile GH_TAGNAME and distinfo still point at the old"
    note "commit; update them once the $new release tag is pushed"
}

# Runs a full bump in a throwaway copy of the repository and fails unless
# exactly the expected files changed and every location agrees afterwards.
selftest() {
    local tmp hashdir changed expected old
    tmp="$(mktemp -d)"
    hashdir="$(mktemp -d)"
    # Expand now: both are local to this function, but the trap runs at exit.
    trap "rm -rf -- '$tmp' '$hashdir'" EXIT
    note "selftest: copying the repository to $tmp"
    (cd "$root" && tar -cf - --exclude=.git --exclude=build \
        --exclude=out --exclude=3rd-party .) | tar -xf - -C "$tmp"
    printf '\n## [9.9.9] - %s\n\n- Selftest entry.\n\n' "$(date -R)" \
        >> "$tmp/CHANGELOG.md"

    (cd "$tmp" && find . -type f -exec sha256sum {} + | sort) \
        > "$hashdir/before"

    old="$(current_version)"
    PADDLEFISH_ROOT="$tmp" "$root/scripts/set-version.sh" 9.9.9 \
        -m "Selftest bump."
    PADDLEFISH_ROOT="$tmp" "$root/scripts/set-version.sh" --check

    (cd "$tmp" && find . -type f -exec sha256sum {} + | sort) \
        > "$hashdir/after"
    diff "$hashdir/before" "$hashdir/after" > "$hashdir/diff" || true
    changed="$(grep -E '^[<>] [0-9a-f]{64}  ' "$hashdir/diff" \
        | sed -e 's/^[<>] [0-9a-f]\{64\}  //' -e 's|^\./||' | sort -u)"
    expected="$(printf '%s\n' \
        CMakeLists.txt \
        packaging/arch/PKGBUILD \
        packaging/rpm/paddlefish.spec \
        debian/changelog \
        freebsd/Makefile \
        freebsd/pkg-plist \
        | sort)"
    # A bump across majors also rewrites the Debian runtime package name
    # and renames its .install file (the selftest target major is 9).
    if [ "${old%%.*}" != 9 ]; then
        expected="$(printf '%s\n' "$expected" \
            debian/control \
            "debian/libpaddlefish${old%%.*}.install" \
            debian/libpaddlefish9.install | sort)"
    fi
    [ "$changed" = "$expected" ] || {
        echo "set-version.sh: selftest changed unexpected files:" >&2
        echo "$changed" >&2
        return 1
    }
    note "selftest passed"
}

case "${1:-}" in
    --check)
        check || exit 1
        ;;
    --selftest)
        selftest
        ;;
    -h | --help)
        usage
        ;;
    "")
        usage >&2
        exit 1
        ;;
    *)
        new="$1"
        shift
        msg="Version bump to $new."
        while [ $# -gt 0 ]; do
            case "$1" in
                -m | --message)
                    [ $# -ge 2 ] || die "$1 needs a value"
                    msg="$2"
                    shift 2
                    ;;
                *)
                    die "unknown argument: $1"
                    ;;
            esac
        done
        bump "$new" "$msg"
        ;;
esac
