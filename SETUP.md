# Setup tutorial: use your own Minecraft libraries

This guide avoids hosting Minecraft binaries. Use only software you have obtained legitimately and only perform local extraction/analysis if permitted by the applicable licenses and law. Do not use unofficial APK sites, bypass game licensing, or access another person's device. If you cannot access the exact version through an authorized source, stop or choose a legally available version and revalidate all version-specific hooks.

## 1. Prepare your workspace

On a computer with Git and Python 3:
```sh
git clone https://github.com/RealBatu20/LibrariesOfMCPE26.71.git
cd LibrariesOfMCPE26.71
mkdir -p .local/apks/minecraft .local/apks/levi
```

On Android with Termux (official Termux distribution):
```sh
pkg upgrade
pkg install git python android-tools unzip
termux-setup-storage
git clone https://github.com/RealBatu20/LibrariesOfMCPE26.71.git
cd LibrariesOfMCPE26.71
mkdir -p .local/apks/minecraft .local/apks/levi
```

Keep the working copy in Termux home, not shared storage. The extraction helper works on desktop Python and Termux; full Android NDK cross-compilation ordinarily requires a supported desktop host. Do not assume the Linux x86-64 NDK tools run directly on an ARM64 phone.

## 2. Obtain Minecraft legitimately

Install Minecraft from [Google Play](https://play.google.com/store/apps/details?id=com.mojang.minecraftpe) using your own entitlement. The reference version is Bedrock 1.26.71.1; newer official versions are not interchangeable at the native ABI level. If LeviLauncher provides an official Google Play download, use its supported flow with your own entitled account. Never distribute those downloads.

If you already have an authorized local APK or split APKs ready for permitted analysis, copy them to `.local/apks/minecraft/`. For example, on Termux, using your own accessible Download folder:
```sh
cp -i "$HOME/storage/downloads/Minecraft.apk" .local/apks/minecraft/
```

Rename the example source path to match your actual file. For split app installs, copy all the relevant APK files, particularly the ARM64 split. An .apks or .xapk archive is a container: extract its APK files using a suitable local archive tool and keep them private. Do not install or trust an unknown APK.

### Optional: obtain installed APK paths via authorized ADB

On a computer, install official [Android platform tools](https://developer.android.com/tools/releases/platform-tools), connect your own phone, enable USB debugging, and approve that computer on-device. On Android 11+ you can alternatively use supported wireless debugging and Termux's android-tools: pair with the device's displayed pairing address/port, then connect using its separate debugging address/port. Disable debugging when finished.

```sh
adb devices
adb shell dumpsys package com.mojang.minecraftpe | grep -E 'versionName=|versionCode='
adb shell pm path com.mojang.minecraftpe
```

If more than one authorized device is connected, select the intended serial with `adb -s SERIAL` for every command. The next script assumes exactly one authorized device. Use only if permitted by the app/platform terms and your device grants access; do not use root or security bypasses if access is denied.

```sh
adb shell pm path com.mojang.minecraftpe | tr -d '\r' | while IFS= read -r line; do
  case "$line" in
    package:*)
      path="${line#package:}"
      adb pull "$path" ".local/apks/minecraft/$(basename "$path")" </dev/null || exit 1
      ;;
  esac
done
```

Keep every resulting split APK private. Inspect the local package with Android SDK `aapt` or `apkanalyzer` and verify its signature/provenance with `apksigner` and your trusted installation. A signature verification success alone does not identify Mojang's signing key. Record versionName/versionCode when matching a specific target. An imported launcher profile may be a different version than the system package; if that profile is not exposed via a supported export, this ADB procedure does **not** retrieve it.

## 3. Extract ARM64 native libraries locally

With the APK(s) in place:
```sh
python3 scripts/extract_libs.py --kind minecraft .local/apks/minecraft/*.apk
```

The helper reads the APK ZIP entries under `lib/arm64-v8a/`, checks the ELF architecture, rejects conflicting copies and writes to:

- `.local/extracted/minecraft/arm64-v8a/libminecraftpe.so`
- other ARM64 libraries actually present in your APK(s), if any
- `.local/extracted/minecraft/inventory.json` (private SHA-256 and size data)

Do not fabricate missing libraries. If libminecraftpe.so is not found, confirm you supplied the ARM64 split and the correct authorized app. If output already exists, move the old local output to another private location before re-running so versions cannot be mixed.

For manual inspection only:
```sh
unzip -l .local/apks/minecraft/base.apk
```

Look for `lib/arm64-v8a/libminecraftpe.so` in base or other splits. The script does not extract app assets, DEX files, signing keys, user data, or unrelated architectures; it cannot verify your legal entitlement or the exact game version.

## 4. LeviLauncher and matching SDK

Use [LeviLauncher Android v1.7.8](https://github.com/LiteLDev/LeviLauncher-Android/releases/tag/v1.7.8) for the reference build. For supported development, prefer official SDK/source interfaces; clone the official launcher at the matching tag with submodules:
```sh
git clone --branch v1.7.8 --recurse-submodules https://github.com/LiteLDev/LeviLauncher-Android.git .local/LeviLauncher-Android
git -C .local/LeviLauncher-Android submodule status --recursive
```

If you have an official launcher APK locally and its license permits extraction, put it under `.local/apks/levi/` and run:
```sh
python3 scripts/extract_libs.py --kind launcher .local/apks/levi/*.apk
```
The helper writes launcher libraries separately. It does not claim this is a complete SDK or a drop-in replacement for Preloader headers. Use the tag's pinned Preloader submodule and real build instructions. Never mix launcher and game libraries based solely on matching filenames.

## 5. Install official Android development tools

On a supported desktop, install Android Studio or Android SDK command-line tools following [official instructions](https://developer.android.com/tools/sdkmanager). In SDK Manager select Android 15/API 35, Build Tools 35.0.0, NDK r28c (28.2.13676358), and Platform Tools. If using the legacy sdkmanager command:
```sh
sdkmanager --list
sdkmanager "platform-tools" "platforms;android-35" "build-tools;35.0.0" "ndk;28.2.13676358"
```
Use the official SDK UI/CLI to review and accept applicable licenses. Verify the exact package revisions installed. Set ANDROID_HOME and ANDROID_NDK_HOME according to your actual SDK location. For native C++ builds, use the matching NDK CMake toolchain (`ANDROID_ABI=arm64-v8a`) and the mod project's required minimum Android API.

## 6. Optional Java modding tools

Download Vineflower 1.12.0 from its [official releases](https://github.com/Vineflower/vineflower/releases), keep in `.local/tools/` and use its documented CLI only on authorized input. For java2cpp see [upstream](https://github.com/mesut146/java2cpp); check licensing before modifying/distributing code or helper headers. Use a supported JDK and Maven per its README. Do not publish Java client.jar, generated decompiled Mojang classes, or official assets. See [third-party notes](THIRD_PARTY.md).

## 7. Verify the game binary before building

From a supported desktop host with the NDK installed, use its host-specific LLVM tools (for example on Linux x86-64):
```sh
LIB=".local/extracted/minecraft/arm64-v8a/libminecraftpe.so"
LLVM="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/bin"
"$LLVM/llvm-readelf" -h -n -d "$LIB"
```

Look for ELF64 little-endian AArch64, Build ID in the notes (where present), and DT_NEEDED dependencies. On Termux, equivalent readelf tools may be installed separately. Compare build identifiers and SHA-256 to your own private reference inventory. Do not assume filename, launcher version, or wildcard manifest proves ABI compatibility. Device runtime testing is separate.

## 8. Use with an AI coding agent

Open [AGENTS.md](AGENTS.md), then the [master prompt](LeviLaunchroid_Native_Forge_V1.24.0_MASTER_PROMPT.txt). Tell the agent your actual local input locations, versions, and permission scope. Request local-only analysis; never upload the APK or game library to an AI service. If your agent runs remotely and cannot access the file locally in an authorized environment, ask it to generate local commands or work on original source without the binary.

## 9. Publish only original/authorized mod files

The repository is intentionally documentation and tools-from-source only. Check `git status`, `git diff --cached --name-only` and archive contents before committing. Never force-add ignored game files, upload them to Releases/CI/LFS, or restore old binary links. See [THIRD_PARTY.md](THIRD_PARTY.md). Local extraction and compilation are not a blanket legal authorization. If in doubt, get permission from the relevant rights holder or omit the dependency.
