# How to publish a MediaMuster update

People get MediaMuster from your download page. Installed copies read a small file called an **appcast** to find out what version you’ve released and where to get it. GitHub makes that file for you. [MediaMuster download page](https://martymclean.com/mediamuster/)

- **On Mac**, choose **MediaMuster → Check for Updates…**. If the appcast lists a newer version, Sparkle offers to download and install it.
- **On Windows**, choose **Help → Check for Updates…**. If there’s a newer version, **Get update** opens your download page so the user can get the new ZIP.

With automatic checks turned on, the app also checks on its own. People with an older copy that has no update menu need to download a newer copy from your page once.

Your starter Mac appcast has no release listed yet. That’s why your Mac now says **“You’re up to date!”**. The first real release replaces that starter file.

## What goes where?

Cloudflare calls your online storage folder an **R2 bucket**. All four files go at the top of that bucket, under `https://cdn.martymclean.com/`. Here’s an example for version **1.0.0**.

| File in the bucket | What it’s for | On the next release |
| --- | --- | --- |
| `MediaMuster-1.0.0-Mac.dmg` | The Mac app download | Add a new DMG with the new version in its name. |
| `MediaMuster-1.0.0-Win.zip` | The Windows app download | Add a new ZIP with the new version in its name. |
| `MediaMuster-appcast-Mac.xml` | The update notice v1 Mac copies read | Replace it when you publish a v1 release. |
| `MediaMuster-appcast-Win.xml` | The update notice v1 Windows copies read | Replace it when you publish a v1 release. |

## How does the app know which version is newest?

Each copy of MediaMuster has its own version number built into it. When it checks for updates, it reads the appcast for its platform and major version and compares the advertised version with its own. Your release process puts one version in each appcast.

For example, say someone has **1.0.0**. You upload the **1.0.1** downloads to R2. Their app still sees **1.0.0** until you replace the appcast. On the next check, it sees **1.0.1** and offers the update. Someone already running **1.0.1** sees **“You’re up to date!”**. That’s why each new release needs a higher version number, even for a one-line fix. [Sparkle updates](https://sparkle-project.org/documentation/publishing/) · [WinSparkle updates](https://winsparkle.org/guides/publishing-updates/)

### What happens when I release v2?

**V1 customers keep getting v1 fixes.** Pushing a tag starts the GitHub build. The build chooses the two filenames from the app version in that commit. When you upload them to the top of your R2 bucket, keep their exact names.

| Installed app | Mac feed | Windows feed |
| --- | --- | --- |
| 1.x | `MediaMuster-appcast-Mac.xml` | `MediaMuster-appcast-Win.xml` |
| 2.x | `MediaMuster2-appcast-Mac.xml` | `MediaMuster2-appcast-Win.xml` |

For example, publish **2.0.0** and then **1.9.1**. Someone on **1.9.0** is offered **1.9.1**. Someone on **2.0.0** is up to date until you publish a newer 2.x release.

When v2 goes on sale, you can add a purchase link to the Markdown notes for a v1 fix. The update button still offers that v1 fix. Customers who buy the upgrade install v2 separately. Once they run v2, it reads the v2 feed. The v2 app is responsible for checking their licence code.

## Once, before your first release with updates

GitHub uses your private signing key to sign Mac updates. In your GitHub project, open **Settings → Secrets and variables → Actions**. If `SPARKLE_PRIVATE` is listed, go straight to step 1. If it’s missing, add it from your Mac’s Keychain. The matching public key, `SPARKLE_PUBLIC`, is already in the project and ships with the Mac app so it can check each update. [Signing key setup](reference/app-update-distribution.md#signing-key-and-ci-setup)

## Each time you release a version

### 1. Write the notes, then have GitHub build the release

Every release needs a Markdown file in `docs/releases/`, named after the version. It can be empty. The file for **1.0.0** is already there and is empty. If the file for a release is missing, the release build stops and tells you which file to add.

For example, before tagging `v1.0.1`, create **`docs/releases/1.0.1.md`** and include it with the changes you send to GitHub. If you have notes to share, copy the example and replace its bullets with what changed for the customer. GitHub puts the same notes in both appcasts. [Open the example](releases/example.md)

You can also ask Codex to prepare it in plain English.

> Prepare MediaMuster version 1.0.1 for release. Help me write its release notes and show me the changes before pushing anything.

When you’re ready, ask Codex to send the approved changes and matching **tag** to GitHub. The tag (for example, `v1.0.0`) tells GitHub which version to build. Open the build run for that tag and wait for **Publish Release** to show a green check. [MediaMuster build runs](https://github.com/mrtymcln/MediaMuster/actions/workflows/build.yml)

### 2. Download the four files from GitHub

- On **Releases**, open the new version and download its Mac DMG and Windows ZIP under **Assets**. Keep both exactly as downloaded. [MediaMuster releases](https://github.com/mrtymcln/MediaMuster/releases)
- In the same **Actions** run from step 1, scroll to **Artifacts**. Download `MediaMuster-1.0.0-Update-Feeds` and unzip that download to get the two XML files. [GitHub’s artifact download guide](https://docs.github.com/en/actions/managing-workflow-runs-and-deployments/managing-workflow-runs/downloading-workflow-artifacts)

### 3. Upload the two app downloads to Cloudflare

In Cloudflare, open **R2 Object Storage** and select the bucket containing your old downloads. Click **Upload** and drop the new DMG and Windows ZIP alongside them. The filename becomes the end of the address, for example `https://cdn.martymclean.com/MediaMuster-1.0.0-Mac.dmg`. [Cloudflare’s upload guide](https://developers.cloudflare.com/r2/objects/upload-objects/)

### 4. Update the download page

Open `~/Developer/site/mediamuster/index.html` on your Mac (the `~` means your home folder). Under **Download**, copy the newest two rows above the originals. In the first new row, change the version and release date. In the second, change the version in **both** download links.

You use **Cloudflare Pages Direct Upload**. Open **Workers & Pages**, select the existing Pages project for `martymclean.com`, and choose **Create a new deployment → Production**. Upload the whole `~/Developer/site` folder and deploy it. That folder includes your home page and the rest of your site. [Cloudflare Pages upload guide](https://developers.cloudflare.com/pages/get-started/direct-upload/)

Open the live page and click **macOS** and **Windows** in the new row. Check that both downloads have the new version in their filenames. [Live download page](https://martymclean.com/mediamuster/)

### 5. Upload the appcasts last

In the same R2 bucket, upload the two XML files from step 2 using their generated names. The first release of a major version adds its feeds. Later releases replace that same pair. **Upload these last** so anyone who sees the update can download it immediately.

Open each appcast for that major version in your browser and look for the new version number. Then try **Check for Updates…** in an older copy from the same major version that has the updater. It should offer the release. A copy already running the new version should say it’s up to date. [V1 Mac appcast](https://cdn.martymclean.com/MediaMuster-appcast-Mac.xml) · [V1 Windows appcast](https://cdn.martymclean.com/MediaMuster-appcast-Win.xml)

## Where will people see the notes?

People see the notes in the **Mac and Windows update windows** when MediaMuster offers a newer version. An empty file leaves the update prompt with just the normal version information and controls.

If you want the same notes on the website, copy the bullets under **What’s new** on the download page. To show them on the GitHub release itself, open **Releases**, edit the release with the pencil, paste the Markdown, and choose **Update release**. [Editing a GitHub release](https://docs.github.com/en/repositories/releasing-projects-on-github/managing-releases-in-a-repository#editing-a-release)

### Where do previous releases’ notes go?

Keep each update’s file in the app project. After releasing 1.0.0, 1.0.1 and 1.1.0, the folder would look like this.

```text
docs/releases/
  example.md
  1.0.0.md
  1.0.1.md
  1.1.0.md
```

When you release **1.1.0**, put only the changes for **1.1.0** in its file. The build reads that one file for both update windows, even for someone upgrading from **1.0.0**. The earlier files are your history. If you want a combined **Version history** on the website, put the newest version at the top and previous releases underneath with their own headings.

## Does the website need its own GitHub repository?

Direct Upload works on its own. For a site you update occasionally, editing the folder on your Mac and uploading it is the simplest option. A GitHub repository is useful if you also want an online copy with a history of your edits. You can keep uploading the same folder to Pages either way.

| Where you keep the website files | Benefit | Trade-off |
| --- | --- | --- |
| On your Mac, with Direct Upload | Fewest steps | You look after your own backups and edit history. |
| Private GitHub repository | You and invited collaborators can see and recover saved edits. The published website stays public. | You need to save and send your edits to GitHub as well. |
| Public GitHub repository | Anyone can browse the source and suggest changes. | Unpublished work and past edits in the repository are visible too. |

### Will the live website update when I send changes to GitHub?

Your current Pages project publishes when it receives an upload. To publish from a private GitHub repository when you push to `master`, you can use either of these setups.

- **Keep your existing Pages project.** In the website repository, set up a GitHub Action that runs on pushes to `master`. Give it a Cloudflare API token with Pages deployment permission and the account ID. Set its destination to your existing Pages project and its production branch. Each successful run publishes the whole website folder on `martymclean.com`. Include everything the site uses, such as images, CSS and the other pages. [Direct Upload from GitHub Actions](https://developers.cloudflare.com/pages/how-to/use-direct-upload-with-continuous-integration/)
- **Have Cloudflare publish from GitHub.** Create a new Git-connected Pages project, grant it access to the website repository, and choose the production branch. Test the new site on its preview address before moving `martymclean.com` over. Cloudflare supports both private and public repositories. [Cloudflare Git integration](https://developers.cloudflare.com/pages/get-started/git-integration/) · [Direct Upload project limits](https://developers.cloudflare.com/pages/get-started/direct-upload/)

Each successful production deployment takes the place of the version visitors see. For example, uploading an edited `mediamuster/index.html` as part of the site changes the live download page at the same address. Cloudflare keeps recent successful deployments available under **Deployments** if you want to roll back. Your app downloads and XML feeds live separately in R2 and have their own upload steps 3 and 5. [Cloudflare Pages rollbacks](https://developers.cloudflare.com/pages/configuration/rollbacks/)
