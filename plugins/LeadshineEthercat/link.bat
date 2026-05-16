@echo off
cd /d "%~dp0"
set PATH=C:\Qt\Qt5.14.0\Tools\mingw730_64\bin;C:\Qt\Qt5.14.0\5.14.0\mingw73_64\bin;%PATH%
g++ -Wl,-s -shared -Wl,-subsystem,windows -mthreads -Wl,--out-implib,..\..\output\plugins\libLeadshineEthercat.a -o ..\..\output\plugins\LeadshineEthercat.dll LeadshineEthercatPlugin.o moc_LeadshineEthercatPlugin.o -L..\..\dll64 -lLTDMC C:\Qt\Qt5.14.0\5.14.0\mingw73_64\lib\libQt5Core.a
if exist "..\..\output\plugins\LeadshineEthercat.dll" (
    echo Build successful!
    dir ..\..\output\plugins\LeadshineEthercat.dll
) else (
    echo Build FAILED!
)
