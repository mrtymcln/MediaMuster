# App update distribution

MediaMuster v1.0.0 ships a macOS DMG and a Windows portable ZIP. Revisit an MSI if post houses or networks request managed deployment. Both platforms will use a shared Qt action for manual update checks and expose preferences for automatic checks.

## macOS

Pin Sparkle **2.9.6** to retain MediaMuster’s macOS 11 deployment target. Sparkle 2.10 requires macOS 12. The [CMake build](../../CMakeLists.txt) already supports Objective-C++ and a universal app. [Sparkle compatibility](https://sparkle-project.org/documentation/upgrading/)

- Embed `Sparkle.framework` in `Contents/Frameworks`, preserving symlinks and executable permissions. Use an Objective-C++ wrapper with ARC to create `SPUStandardUpdaterController` on the main thread. Connect the Qt **Check for Updates…** action to `checkForUpdates:` and observe `canCheckForUpdates` for its enabled state. Set `SUFeedURL` and `SUPublicEDKey` in the [Info.plist template](../../res/Info.plist.in). [Qt integration](https://sparkle-project.org/documentation/programmatic-setup/)
- Extend [macOS packaging](../../.github/cmake/package-macos.cmake) to sign Sparkle’s retained XPC services, helper tools and updater app before signing the framework and outer app. Preserve required entitlements. Sign, notarise and staple the DMG before using `generate_appcast` to sign the final bytes. Increment `CFBundleVersion` for each update. [Nested signing](https://sparkle-project.org/documentation/sandboxing/) · [Appcast generation](https://sparkle-project.org/documentation/)
- Defer installation and relaunch during scans, file operations, recovery and pending user decisions. Share the shutdown decision with the [main window](../../src/ui/main_window.cpp) and [file operation controller](../../src/ui/file_operation_controller.h).

## Windows

Bundle WinSparkle **0.9.4** for portable update notifications. Set the app version and feed URL, initialize after showing the main window, and connect **Check for Updates…** to `win_sparkle_check_update_with_ui()`. [WinSparkle C/C++ integration](https://winsparkle.org/guides/integrating-winsparkle/)

Give the appcast item a `<sparkle:version>` and a `<link>` pointing to `https://martymclean.com/mediamuster`. Omit `<enclosure>` so **Get update** opens the downloads page in the browser. The user chooses a version and can finish active work before closing MediaMuster and extracting the ZIP. Users of releases that predate notifications need one manual download to acquire the updater. [WinSparkle appcast handling](https://github.com/vslavik/winsparkle/blob/v0.9.4/src/appcast.h#L102-L107) · [Browser action](https://github.com/vslavik/winsparkle/blob/v0.9.4/src/ui.cpp#L676-L684)

## Signing key recovery

If resetting the development Mac, do it before generating the Sparkle key. First confirm a clean checkout builds and passes tests, then back up local work, notarisation credentials and account recovery details. Export the Developer ID Application identity with its private key as a password-protected `.p12` and verify that the backup can sign. After reinstalling, rebuild and notarise the current app to check the toolchain. [Apple signing identity export](https://developer.apple.com/documentation/xcode/sharing-your-teams-signing-certificates)

Sparkle’s `generate_keys` stores its private key in the login Keychain. Use `-x` to export it to encrypted storage and `-f` to test restoration. Embed only the public key. Keep the Developer ID identity and Sparkle key recoverable independently because changing both in one update can break key rotation. If enabling `SURequireSignedFeed`, also enable `SUVerifyUpdateBeforeExtraction` and re-sign modified feeds and release notes. [Sparkle keys and rotation](https://sparkle-project.org/documentation/) · [Signed feed settings](https://sparkle-project.org/documentation/customization/)

## Publishing and verification

1. Serve `macos/appcast.xml`, `windows/portable/appcast.xml` and versioned downloads under `releases/<version>/` over HTTPS on an R2 custom domain. Give release CI a bucket-scoped upload credential. [R2 custom domains](https://developers.cloudflare.com/r2/buckets/public-buckets/) · [R2 authentication](https://developers.cloudflare.com/r2/api/tokens/)
2. Extend the [release workflow](../../.github/workflows/build.yml) to upload the finished packages and release notes, verify the public downloads, and make the release selectable on the downloads page before publishing the feeds. Cache immutable packages for a long period. Bypass caching for appcasts or use a short TTL and purge when publishing. [R2 caching and consistency](https://developers.cloudflare.com/r2/reference/consistency/)
3. Exercise a signed, notarised DMG update on Big Sur. Check refusal of invalid signatures, OS compatibility filtering, deferral during an active job and restart. From an older updater-enabled portable copy, verify that **Get update** opens the version picker while the app keeps running. Check unavailable feeds on both platforms. [Sparkle update testing](https://sparkle-project.org/documentation/)
