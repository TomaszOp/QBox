PL
==
Skopiuj katalog QBox do glownego katalogu karty SD (FAT32).

  QBox/pak      pliki gry: pak0.pak (shareware 1.06 albo wlasna kopia gry),
                w pelnej wersji takze pak1.pak
  QBox/config   autoexec.cfg z wlasnymi komendami oraz config.cfg,
                w ktorym gra zapisuje ustawienia z menu
  QBox/save     zapisy gry

Nazwe katalogu QBox ustawia MAIN_DIR w pliku include/config.h.
Po jej zmianie skompiluj program od nowa i zmien nazwe katalogu na karcie.

EN
==
Copy the QBox directory to the main directory of the SD card (FAT32).

  QBox/pak      game files: pak0.pak (shareware 1.06 or your own copy of the
                game), for the full version also pak1.pak
  QBox/config   autoexec.cfg with your own commands, and config.cfg, where the
                game saves the settings from its menu
  QBox/save     saved games

The name of the QBox directory is set by MAIN_DIR in include/config.h.
After changing it build the program again and rename the directory on the card.
