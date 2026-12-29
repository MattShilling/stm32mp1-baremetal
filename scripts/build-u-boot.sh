#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
FRAGMENT="${REPO_ROOT}/scripts/u-boot-baremetal.config"
MENUCONFIG=0
BOARD=""

usage() {
	cat <<EOF
Usage: scripts/build-u-boot.sh [--board <board|1-3>] [--menuconfig]

Boards (mainline U-Boot v2026.10 DEVICE_TREE):
  1 | stm32mp157a-dk1   -> st/stm32mp157a-dk1
  2 | stm32mp157c-dk2   -> st/stm32mp157c-dk2
  3 | stm32mp157f-dk2   -> st/stm32mp157f-dk2

Note: stm32mp157d-dk1 and stm32mp157c-osd32mp1-brk do not have DTS files in
mainline U-Boot v2026.10. Prebuilt OSD32MP1-BRK images live in
bootloaders/u-boot-images/osd32mp1-brk/.
EOF
}

while [ "$#" -gt 0 ]; do
	case "$1" in
		--board|-b)
			BOARD="${2:-}"
			shift 2
			;;
		--menuconfig)
			MENUCONFIG=1
			shift
			;;
		--help|-h)
			usage
			exit 0
			;;
		*)
			echo "Unknown argument: $1" >&2
			usage >&2
			exit 1
			;;
	esac
done

if [ -z "$BOARD" ]; then
	echo "What board do you want to build for?"
	echo "1) STM32MP157A-DK1"
	echo "2) STM32MP157C-DK2"
	echo "3) STM32MP157F-DK2"
	read -r -p "Enter a number 1-3 (or board name): " BOARD
fi

DT=""
case "$BOARD" in
	1|stm32mp157a-dk1|st/stm32mp157a-dk1)
		DT="st/stm32mp157a-dk1"
		;;
	2|stm32mp157c-dk2|st/stm32mp157c-dk2)
		DT="st/stm32mp157c-dk2"
		;;
	3|stm32mp157f-dk2|st/stm32mp157f-dk2)
		DT="st/stm32mp157f-dk2"
		;;
	*)
		echo "Unsupported board: '$BOARD'" >&2
		usage >&2
		exit 1
		;;
esac

# Prefer GNU tools on macOS if installed via Homebrew
MAKE_CMD="make"
if [ "$(uname -s)" = "Darwin" ]; then
	if command -v gmake >/dev/null 2>&1; then
		MAKE_CMD="gmake"
	fi
	for d in /opt/homebrew/opt/gnu-sed/libexec/gnubin /opt/homebrew/opt/coreutils/libexec/gnubin /opt/homebrew/opt/make/libexec/gnubin; do
		if [ -d "$d" ]; then
			export PATH="$d:$PATH"
		fi
	done
fi

# Allow a local Arm GNU Toolchain install if arm-none-eabi-gcc isn't on PATH
if ! command -v arm-none-eabi-gcc >/dev/null 2>&1; then
	for d in "$HOME"/opt/arm-gnu-toolchain-*/bin; do
		if [ -x "$d/arm-none-eabi-gcc" ]; then
			export PATH="$d:$PATH"
			break
		fi
	done
fi

JOBS="$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)"

cd "${REPO_ROOT}/third-party/u-boot"

set -x

"$MAKE_CMD" O=build mrproper
"$MAKE_CMD" O=build CROSS_COMPILE=arm-none-eabi- stm32mp15_basic_defconfig

if [ -f "$FRAGMENT" ]; then
	KCONFIG_CONFIG=build/.config scripts/kconfig/merge_config.sh -m -O build build/.config "$FRAGMENT"
	"$MAKE_CMD" O=build CROSS_COMPILE=arm-none-eabi- olddefconfig
fi

if [ "$MENUCONFIG" -eq 1 ]; then
	"$MAKE_CMD" O=build CROSS_COMPILE=arm-none-eabi- menuconfig
fi

EXTRA_MAKE_ARGS=()
if [ "$(uname -s)" = "Darwin" ]; then
	if [ -x /opt/homebrew/bin/bash ]; then
		_bash_shim="$(mktemp -d)"
		ln -s /opt/homebrew/bin/bash "${_bash_shim}/bash"
		trap 'rm -rf "$_bash_shim"' EXIT
		export PATH="${_bash_shim}:${PATH}"
		EXTRA_MAKE_ARGS+=(SHELL=/opt/homebrew/bin/bash CONFIG_SHELL=/opt/homebrew/bin/bash)
	fi
	_host_ldflags="-undefined dynamic_lookup"
	_host_cflags=""
	if command -v brew >/dev/null 2>&1; then
		_ossl_prefix=""
		for _pkg in openssl@3 openssl openssl@4; do
			_cand="$(brew --prefix "$_pkg" 2>/dev/null || true)"
			if [ -n "$_cand" ] && [ -d "${_cand}/include/openssl" ]; then
				_ossl_prefix="$_cand"
				break
			fi
		done
		if [ -n "$_ossl_prefix" ]; then
			_host_cflags="-I${_ossl_prefix}/include"
			_host_ldflags="${_host_ldflags} -L${_ossl_prefix}/lib"
		fi
	fi
	if [ -n "$_host_cflags" ]; then
		EXTRA_MAKE_ARGS+=(HOSTCFLAGS="$_host_cflags")
	fi
	EXTRA_MAKE_ARGS+=(HOSTLDFLAGS="$_host_ldflags")
fi
"$MAKE_CMD" -j"$JOBS" O=build DEVICE_TREE="$DT" CROSS_COMPILE=arm-none-eabi- "${EXTRA_MAKE_ARGS[@]}" all
