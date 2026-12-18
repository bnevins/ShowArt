REM copy ..\..\dist\*.* "C:\Program Files\Elf\Showart"
set target=C:\bin\Elf\Showart
echo %target%
copy \dev\cpp\win\showart\bin\Debug\Showartd.exe %target%
copy \dev\cpp\win\showart\bin\Release\Showart.exe %target%
copy \dev\cpp\win\showart\bin\Debug\bndibd.dll %target%
copy \dev\cpp\win\showart\bin\Release\bndib.dll %target%
set target=%GOOGLE_DRIVE%\showart
mkdir %target%
copy \dev\cpp\win\showart\bin\Release\Showart.exe %target%
copy \dev\cpp\win\showart\bin\Release\bndib.dll %target%
set target=
