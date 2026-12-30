# Minecraft Bedrock Native Modding Resources

A community-maintained reference for developing native Android ARM64 mods with LeviLauncher. Maintained by TheRealBatu (RealBatu20).

**This repository is a documentation and setup resource, not a distribution of Minecraft or its libraries.** You must obtain the game yourself through an authorized source and use it only as permitted by applicable terms and law.

## Start here

- [Setup and local library extraction tutorial](SETUP.md)
- [AI coding-agent instructions](AGENTS.md)
- [LeviLaunchroid Native Forge v1.24.0 master prompt](LeviLaunchroid_Native_Forge_V1.24.0_MASTER_PROMPT.txt)
- [Local extraction helper](scripts/extract_libs.py)
- [Third-party links and licensing notes](THIRD_PARTY.md)

### Reference build

| Component | Version |
|---|---|
| Minecraft Bedrock Android | 1.26.71.1 |
| LeviLauncher Android | 1.7.8 |
| Target architecture | arm64-v8a / AArch64 |
| Android NDK | r28c |
| Android SDK / build tools | API 35 / 35.0.0 |

These are reference targets, not proof of compatibility with every matching Minecraft version. Revalidate game and launcher ABI, ELF Build ID and hashes whenever either updates.

## What changed

Minecraft APKs, native libraries, Java client JARs and bundled third-party tool archives are not included in the current repository tree. Dependencies are obtained locally from the official distributor or their upstream project links. Do not upload any extracted game files, copyrighted game code, or SDK archives to this repository, Git LFS, Releases, issues or CI artifacts. Keep private inputs in ignored `.local/`.

This project is unofficial and is not affiliated with Mojang, Microsoft or LeviMC. The guide does not grant permission to copy or redistribute third-party files or guarantee that all uses are lawful. Follow the [Minecraft EULA](https://www.minecraft.net/en-us/eula), [Minecraft Usage Guidelines](https://www.minecraft.net/en-us/usage-guidelines), your store's terms, SDK terms and each tool's license. If a particular extraction or analysis is not permitted, do not perform it.

Contributions of original documentation, scripts and separately licensed code are welcome. Please report outdated links and version mismatches; do not attach proprietary game binaries to reports.
