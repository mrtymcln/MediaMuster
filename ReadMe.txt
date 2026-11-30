MEDIAMUSTER 1.0.0
by Marty McLean

This app helps editors and assistants manage their Avid media.
Find your media files. Copy or move to another drive. Safely delete.

INSTALL ON MACOS
Drag and drop MediaMuster.app into your Applications folder.
Eject the disk image, then launch MediaMuster.app from Applications.

INSTALL ON WINDOWS
Installer: Open the MSI, follow the setup prompts, then launch MediaMuster
from the Start menu.
Portable: Right-click the ZIP and choose 'Extract All'. Open the extracted
folder and double-click MediaMuster.exe. Keep all extracted files together.

SCANNING A MEDIA DRIVE
Select one or more drives from the Volumes list and click 'Scan Selected'.
If a drive is not recognised, choose 'Refresh Volumes' or 'Add Folder or Volume'
from the File menu. Each scan replaces the last one.

Each row in the table represents a physical file on disk.

Use the Projects list, the Video or Audio tabs, and the Search box to
narrow things down. For example, selecting the 'Summer Sizzle Reel' project
and the 'Audio' tab will only show audio files from the Summer Sizzle Reel
in the table. The status bar tells you how many files are in view and how much
storage they take up.

FILTER BY BIN
Looking for the media to send with a bin? Open the 'Filter by Bin' tool.
When you load an Avid Bin file, the app automatically intersects the bin(s)
for you. Click 'Done' to see the files that match the bin(s) you loaded.

To work with several bins, tick the bins you want for each step, then
choose an operation. 'Intersect' shows matching files in the current table.
'Subtract' hides matches from the current table.
'Add' brings matches into the table, even if they were previously hidden.
For example, to skip media you've already sent, start with today's bin, then
tick only yesterday's bin and click 'Subtract'.

MANAGE MEDIA
Select the files you want to work with. Open the 'Manage Media' tool, and
choose an operation. You are given a preview before committing.

Copy or Move
Choose 'Copy' to send media to another drive, and keep the originals.
Choose 'Move' when you want the files to live at the new location.
Pick a destination and preview the file paths. If there is a conflict, you
are asked how to proceed:
'Skip' leaves the file alone. 'Keep Both' gives the incoming file a new name.
When you're happy, click 'Copy' or 'Move'.

Delete
Choose 'Delete' and check the filenames in the preview before you commit.
On a local drive, files go to your system bin. If the system bin is
unavailable (or you're on a network drive), MediaMuster can ask if you'd
like to move it safely to its own Trash folder.

Unfinished Business
If a job is interrupted, MediaMuster keeps a journal of operations.
Choose 'Unfinished Business' from the File menu, and 'Resume' the selected job.
In the event of a crash, you are automatically prompted on next launch.

REBALANCE

Avid recommends keeping MXF folders at 5,000 files or fewer.
If they are getting crowded, open the 'Rebalance' tool and select a volume.
The plan covers all eligible MXFs scanned on that volume, even if you've
filtered the table to one bin. Rebalance tries to keep a clip's relatives
together and keeps each workstation's numbered folders separate. Check
the proposed moves before you commit.

ACKNOWLEDGEMENTS
A big shout to Matthew Skiles, who designed the gorgeous app icon.
Beta testing completed by Jack Brown, Ben Gold, Hamada Hanoura,
Nathan Katsikaros, John Lynn, Sandro Mazzanti, Harry B. Miller III,
Jean-Denis Rouette, and Nacho Santana.

MediaMuster uses Qt 6.5 from The Qt Company and its contributors.
The bundled Qt libraries are available under the GNU Lesser General Public
License, version 3.
https://download.qt.io/archive/qt/6.5/6.5.3/single/
https://doc.qt.io/qt-6.5/licenses-used-in-qt.html

MediaMuster and its parsers were developed by examination of files,
with some help from published specifications.

Avid and Media Composer are trademarks of Avid Technology, Inc.
Other trademarks belong to their respective owners.
These names identify the systems MediaMuster works with. Their use does
not imply that their owners endorse or are affiliated with MediaMuster.

MediaMuster © 2026 Marty McLean. All rights reserved.
You may use MediaMuster for any purpose, including commercial work.
Third-party components are covered by their respective licences.
MediaMuster is supplied as-is. To the extent permitted by law, the author
disclaims all warranties and accepts no liability for loss or damage
arising from its use. You retain all rights and remedies that the law
guarantees you.

https://martymclean.com/mediamuster
