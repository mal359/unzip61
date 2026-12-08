                        README7Z.txt
                        ---------------

- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

      Description
      -----------

   The Info-ZIP programs UnZip (version 6.1 and later) and Zip (version
3.1 and later) offer optional support for LZMA compression (method 14),
XZ compression (method 95), and PPMd+ compression (method 98).

      https://pkware.cachefly.net/webdocs/casestudies/APPNOTE.TXT

   Our LZMA implementation uses public-domain code from the LZMA
Software Development Kit (SDK) provided by Igor Pavlov:

      http://www.7-zip.org/sdk.html

Only a small subset of the 7-Zip SDK is used by (and provided with) the
Info-ZIP programs, in an "szip/" subdirectory.

   Minor changes were made to various files to improve portability. 
Indentation was changed to keep "#" in column one.  Some global names
longer than 31 characters were shortened for VMS.  Files named "7z*.h"
were renamed to "Sz*.h", to accommodate some IBM operating systems.

- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

      Building UnZip and Zip with the 7-Zip SDK
      -----------------------------------------

   The build instructions (in the file INSTALL or an OS-specific
INSTALL supplement, in the UnZip and Zip source kits) describe how to
build UnZip and Zip with the 7-Zip SDK, which provides support for
LZMA, XZ, and PPMd+ compression.

- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

      Acknowledgement
      ---------------

   We're grateful to Igor Pavlov for providing the 7-Zip SDK, and to
Dmitry Shkarin for the PPMd+ compression format.  Any problems involving
LZMA, XZ, or PPMd+ compression in Info-ZIP programs should be reported to
neither Mr. Pavlov nor Mr. Shkarin. Instead, please report any problems to
this distribution's repo.

However, any questions on LZMA, XZ, or PPMd+ compression algorithms, or
regarding the original 7-Zip SDK (except as we modified and use it)
should be addressed to the original authors.

- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

      Document Revision History
      -------------------------

      2011-08-14  New.  LZMA SDK version 9.20.  (SMS)

      2011-12-24  Added PPMd from p7zip version 9.20.1.  (SMS)

      2011-12-24  Removed references to 7zFile.[ch], SzFile.[ch].  (SMS)

      2012-04-21  Renamed "lzma/" directory to "szip/".  (SMS)

      2018-11-27  Restructured the kit to replace the common szip/
                  directory with separate lzma/ and ppmd/ directories,
                  to cope with inconsistencies in their current header
                  files.  LZMA SDK version 18.05.  (SMS)
				  
      2025-01-09  7-Zip SDK version 24.09.  (MAL)

      2025-10-10  7-Zip SDK version 25.01.  (MAL)

      2026-11-16  7-Zip SDK version 26.06.  (MAL)
	  
      2026-12-01  Consolidate LZMA, XZ, and PPMd+ support, move all
                  7-Zip SDK files back to szip/, since the inconsistencies
                  between the old p7zip code and the LZMA SDK are now moot.
                  (MAL)
