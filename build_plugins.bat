@echo off
echo Building Aeterna Plugins...

set QT_DIR=C:\Qt\Qt5.14.0\5.14.0\mingw73_64
set PATH=%QT_DIR%\bin;C:\Qt\Qt5.14.0\Tools\mingw730_64\bin;%PATH%

mkdir output\plugins 2>nul

cd plugins\LeadshineEthercat
qmake LeadshineEthercat.pro
mingw32-make clean
mingw32-make -j8
cd ..\..

cd plugins\LeadshinePulse
qmake LeadshinePulse.pro
mingw32-make clean
mingw32-make -j8
cd ..\..

cd plugins\Simulation
qmake Simulation.pro
mingw32-make clean
mingw32-make -j8
cd ..\..

echo Plugins build complete.
pause
