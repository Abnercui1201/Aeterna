@echo off
echo Building LeadshineEthercat Plugin (64-bit)...

set QT_DIR=C:\Qt\Qt5.14.0\5.14.0\mingw73_64
set MINGW_DIR=C:\Qt\Qt5.14.0\Tools\mingw730_64
set PATH=%MINGW_DIR%\bin;%QT_DIR%\bin;%PATH%

cd /d "%~dp0"

echo Cleaning old files...
del /q *.o *.dll moc_*.cpp 2>nul

echo Generating moc...
"%QT_DIR%\bin\moc.exe" -DUNICODE -D_UNICODE -DWIN32 -DMINGW_HAS_SECURE_API=1 -DQT_NO_DEBUG -DQT_PLUGIN -DQT_CORE_LIB -I. -I..\..\shared -I..\..\dll64 -I%QT_DIR%\include -I%QT_DIR%\include\QtCore -I%QT_DIR%\mkspecs\win32-g++ LeadshineEthercatPlugin.h -o moc_LeadshineEthercatPlugin.cpp

echo Compiling...
"%MINGW_DIR%\bin\g++.exe" -c -fno-keep-inline-dllexport -O2 -std=gnu++11 -Wall -Wextra -fexceptions -mthreads -DUNICODE -D_UNICODE -DWIN32 -DMINGW_HAS_SECURE_API=1 -DQT_NO_DEBUG -DQT_PLUGIN -DQT_CORE_LIB -I. -I..\..\shared -I..\..\dll64 -I%QT_DIR%\include -I%QT_DIR%\include\QtCore LeadshineEthercatPlugin.cpp -o LeadshineEthercatPlugin.o

"%MINGW_DIR%\bin\g++.exe" -c -fno-keep-inline-dllexport -O2 -std=gnu++11 -Wall -Wextra -fexceptions -mthreads -DUNICODE -D_UNICODE -DWIN32 -DMINGW_HAS_SECURE_API=1 -DQT_NO_DEBUG -DQT_PLUGIN -DQT_CORE_LIB -I. -I..\..\shared -I..\..\dll64 -I%QT_DIR%\include -I%QT_DIR%\include\QtCore moc_LeadshineEthercatPlugin.cpp -o moc_LeadshineEthercatPlugin.o

echo Linking...
"%MINGW_DIR%\bin\g++.exe" -Wl,-s -shared -Wl,-subsystem,windows -mthreads -Wl,--out-implib,..\..\output\plugins\libLeadshineEthercat.a -o ..\..\output\plugins\LeadshineEthercat.dll LeadshineEthercatPlugin.o moc_LeadshineEthercatPlugin.o -L..\..\dll64 -lLTDMC %QT_DIR%\lib\libQt5Core.a

if exist "..\..\output\plugins\LeadshineEthercat.dll" (
    echo Build successful!
    dir ..\..\output\plugins\LeadshineEthercat.dll
) else (
    echo Build FAILED!
)

pause
