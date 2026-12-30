# Instructions for AI coding agents

Read [SETUP.md](SETUP.md) and [THIRD_PARTY.md](THIRD_PARTY.md) before using the master prompt. These repository-specific input and distribution rules take precedence over older assumptions in the master prompt about attached or bundled tool files.

## Authorized inputs only

- Never fetch Minecraft APKs, game libraries or Java client JARs from unofficial mirrors, this repository's historical commits, torrents or other people's copies. No account/password/token collection, DRM bypass, signature bypass, or access to protected app storage.
- Ask the developer to provide a local APK or APK splits from an installation they are entitled to use, or a locally supplied library if the extraction and intended analysis are permitted. If there is no authorized input, stop the binary-specific investigation and explain what is missing. Do not claim decompilation or runtime verification.
- Use official upstream downloads for launcher, SDK/NDK and optional analysis tools. Follow each license, preserve required notices and do not infer permission from public availability.
- Keep all personal inputs, extracted ELF files, analysis output containing proprietary code, APKs, client JARs and SDK copies in ignored `.local/` (or a private directory outside the repository). Never commit, upload, embed, publish or send them to external services. Do not include them in source archives or generated mod packages.

## Setup checklist

1. Read the requested target versions. Baseline is Bedrock 1.26.71.1, LeviLauncher Android 1.7.8, ARM64. Do not downgrade or silently substitute.
2. Verify package identity, installed app version and signing provenance locally. A split install may contain the game's native library only in the ARM64 split. Get the path list using the authorized device method in SETUP.md. If the official launcher has the required version in its private workspace and no supported export is available, ask for lawfully accessible local inputs instead of bypassing Android protections.
3. Run the local helper only with files explicitly supplied or approved by the developer:
   - `python3 scripts/extract_libs.py --kind minecraft .local/apks/minecraft/*.apk`
   - Optional, separate launcher input: `python3 scripts/extract_libs.py --kind launcher .local/apks/levi/*.apk`
   - Output: `.local/extracted/<kind>/arm64-v8a/`, with a private SHA-256 inventory. The helper does not authenticate license, signature or version; those checks are separate.
4. Use the official Android SDK Manager to install platform/build tools 35 and NDK r28c. Get the Preloader SDK from the launcher release's matching submodule, not by guessing headers or copying unrelated runtime binaries.
5. Read [the master prompt](LeviLaunchroid_Native_Forge_V1.24.0_MASTER_PROMPT.txt). Resolve its legacy archive paths to locally obtained inputs. Optional Java work: use the officially downloaded Vineflower release and upstream java2cpp sources only with appropriate licenses.
6. Inspect ELF architecture, Build ID, SHA-256 and DT_NEEDED locally using the NDK LLVM tools. Record real version/ABI evidence. Do not invent symbols, offsets, hooks or function signatures. Fail safely on missing or changed ABI.
7. Build only original mod code and dependencies licensed for redistribution. Keep the output manifest version settings from the user's current request/master prompt, but do not claim broad compatibility from a wildcard. Deliver only original/authorized mod artifacts, not game code or runtime copies. Audit archives for bundled game/SDK files and credentials before any upload.
8. Report exactly what was tested. A local extractor or host build passing is not proof that an Android Minecraft install works.

## Repository hygiene

Only original instructions, source scripts, metadata, and files explicitly cleared for redistribution belong here. Review staged paths and archive contents before committing. Never restore removed binary assets from an old commit. Do not push a force-rewrite or delete the repository without owner approval.
