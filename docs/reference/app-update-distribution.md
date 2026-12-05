# App update distribution

MediaMuster ships a universal macOS DMG and an x64 Windows portable ZIP. **Check for Updates…** appears in the MediaMuster application menu on macOS and in Help on Windows. Both updaters ask for permission on the second updater-enabled launch when the automatic-check preference is unset. A saved choice, including turning checks off, persists across rebuilds and app updates. An installation that predates these controls needs one manual download.

## macOS

CMake downloads Sparkle 2.9.6 and verifies the archive's SHA-256 digest. This release supports macOS 11 on Intel and Apple Silicon. The bundle contains the framework, its helpers and its licence. Packaging signs the nested components, framework and app, then signs, notarises and staples the DMG. Sparkle uses the app's `CFBundleVersion` to compare versions. Increase the project version for each new update. [Sparkle compatibility](https://sparkle-project.org/documentation/upgrading/) · [Nested signing](https://sparkle-project.org/documentation/sandboxing/)

V1 reads `https://cdn.martymclean.com/MediaMuster-appcast-Mac.xml`. V2 reads `https://cdn.martymclean.com/MediaMuster2-appcast-Mac.xml`. Before restarting, the app waits for active scans, file operations, recovery, exports and pending dialogs to finish.

Before the first release, the CDN can serve an RSS channel with zero items at that URL. Sparkle then reports that the app is up to date. A missing feed returns HTTP 404 and produces a retrieval error. Replace the starter feed with the generated appcast when the signed DMG is available.

## Windows

CMake downloads WinSparkle 0.9.4, verifies its SHA-256 digest and copies the x64 DLL beside MediaMuster.exe. Keep the two together when distributing the portable ZIP. WinSparkle reads the version and feed URL from the executable's resources. [WinSparkle integration](https://winsparkle.org/guides/integrating-winsparkle/)

V1 reads `https://cdn.martymclean.com/MediaMuster-appcast-Win.xml`. V2 reads `https://cdn.martymclean.com/MediaMuster2-appcast-Win.xml`. Each feed contains its release version and a link to the downloads page. **Get update** opens that page in the user's browser. The app keeps running while the user finishes their work. [Downloads page](https://martymclean.com/mediamuster/)

## Signing key and CI setup

The Mac build reads the Ed25519 public key from `SPARKLE_PUBLIC` in `cmake/updater.cmake` and embeds it in the app’s Info.plist under Sparkle’s required name, `SUPublicEDKey`. Its private key is stored in the development Mac's login Keychain under the account `com.McLean.MediaMuster` and service `https://sparkle-project.org`. The Keychain item is named **Private key for signing Sparkle updates**. The Apple Developer ID identity used to sign the app and DMG has its own credentials.

For the first tagged build, set the repository Actions secret `SPARKLE_PRIVATE` to the base64 password value of this Keychain item. In GitHub, open **Settings → Secrets and variables → Actions → New repository secret**. The macOS build job passes the value to Sparkle on standard input when building a release tag. Keep a recoverable backup of both the Sparkle key and the Developer ID identity. Sparkle's pinned `bin/generate_keys` supports export and restore with `--account com.McLean.MediaMuster` and `-x` or `-f`. An exported key file contains the private key and belongs in encrypted storage. [Sparkle key management](https://sparkle-project.org/documentation/)

## Publishing a release

CMake selects the Mac and Windows feed filenames from the app's major version. V1 retains the unnumbered filenames already embedded in existing copies. V2 uses `MediaMuster2-appcast-Mac.xml` and `MediaMuster2-appcast-Win.xml`. CI collects the pair for the tagged version from `build/update-feeds/<version>/`. Uploading that pair under its generated names lets both major versions receive maintenance releases independently. Purchase links belong in the release notes. Licence activation belongs in the purchased app.

1. **Build the release.** Set the release version in `CMakeLists.txt` and `APP_VERSION` in `.github/workflows/build.yml`. Include `docs/releases/<version>.md` for every version. The file may be empty, as it is for 1.0.0. A missing file stops the release build. The macOS build renders any notes to HTML for both appcasts. Commit and push the changes, then push the matching tag, for example `v1.0.0`. Wait for both builds and the **Publish Release** job to succeed. [Example notes](../releases/example.md)
2. **Collect four files.** Download `MediaMuster-1.0.0-Mac.dmg` and `MediaMuster-1.0.0-Win.zip` from the GitHub release. Open the tagged workflow run, scroll to **Artifacts**, download **MediaMuster-1.0.0-Update-Feeds**, and unzip it to get the two XML files. Substitute the new version for each later release. [GitHub Releases](https://github.com/mrtymcln/MediaMuster/releases) · [Build runs](https://github.com/mrtymcln/MediaMuster/actions/workflows/build.yml)
3. **Upload the two builds first.** Open Cloudflare **R2 Object Storage** and select the bucket whose custom domain is `cdn.martymclean.com`. At the top level alongside the older downloads, choose **Upload** and drop in the original DMG and Windows ZIP. Keep their filenames and bytes intact. Test both public URLs by appending each filename to `https://cdn.martymclean.com/`. Older versioned files can stay where they are. [Upload files to R2](https://developers.cloudflare.com/r2/objects/upload-objects/)
4. **Update the landing page.** In the website source, open `mediamuster/index.html`. Under **Download**, copy the newest version row and its two-link row above the originals. In the new rows, set the version, release date, and both versioned CDN filenames. Publish the website using its existing deployment method. In Cloudflare **Workers & Pages**, look for the project serving `martymclean.com`. For a Pages direct-upload project, choose **Create a new deployment → Production** and upload the full website folder containing the top-level `index.html`. If the project shows a connected Git repository, apply the edit there and push to its production branch. Open the live page and click both new links. [Landing page](https://martymclean.com/mediamuster/) · [Pages direct upload](https://developers.cloudflare.com/pages/get-started/direct-upload/) · [Git deployments](https://developers.cloudflare.com/pages/configuration/git-integration/)
5. **Publish the two appcasts last.** Upload the two XML files from the extracted artifact to the same R2 bucket, at the top level. Keep the generated filenames and replace the pair for that major version. Open its two feed URLs and check the release number and download destinations. If either feed still shows the old version, use **Caching → Configuration → Custom Purge → URL** for the affected URL and check again. [Purge a cached file](https://developers.cloudflare.com/cache/how-to/purge-cache/purge-by-single-file/)

## First-release update checks

- [x] GitHub Actions signed a sample file with `SPARKLE_PRIVATE`. MediaMuster’s `SPARKLE_PUBLIC` verified the original and rejected a copy with one extra byte.
- [x] Windows portable update rehearsal. MediaMuster 1.0.0 offered 1.0.1. **Get update** opened the test download page in Edge. **Download for Windows** delivered `MediaMuster-1.0.1-Win.zip`, and the executable inside reported version 1.0.1.
- [x] Confirmed on Windows that MediaMuster remembers the automatic-update check preference after restart.
- [x] Confirmed on macOS Big Sur that an active file job finishes before the app restarts to install a signed update. [Sparkle testing](https://sparkle-project.org/documentation/)
- [x] Checked how Mac and Windows handle an unavailable update feed.
