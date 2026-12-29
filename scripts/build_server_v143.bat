@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "D:\csgo_fullbuild_dsh"
set "PROJ=D:\csgo_fullbuild_dsh\src\game\server\server_win64.vcxproj"
set "LOG=D:\csgo_fullbuild_dsh\server_v143_build.log"
"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe" "%PROJ%" /nologo /v:m /m /nodeReuse:false /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v143 /p:WindowsTargetPlatformVersion=10.0.19041.0 /p:PreBuildEventUseInBuild=false /p:PostBuildEventUseInBuild=false /p:PreLinkEventUseInBuild=false /p:UseEnv=true > "%LOG%" 2>&1
echo MSBUILD_EXIT=%ERRORLEVEL%
