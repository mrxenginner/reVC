@echo off
for %%f in (*PS.hlsl) do if not %%f==fxaa_PS.hlsl if not %%f==postProcess_PS.hlsl if not %%f==fsrEasu_PS.hlsl if not %%f==fsrRcas_PS.hlsl "%DXSDK_DIR%\Utilities\bin\x86\fxc.exe" /T ps_2_0 /nologo /E main /Fo obj\%%~nf.cso %%f
for %%f in (*VS.hlsl) do "%DXSDK_DIR%\Utilities\bin\x86\fxc.exe" /T vs_2_0 /nologo /E main /Fo obj\%%~nf.cso %%f
rem these are too long for ps_2_0
for %%f in (fxaa_PS.hlsl postProcess_PS.hlsl fsrEasu_PS.hlsl fsrRcas_PS.hlsl) do "%DXSDK_DIR%\Utilities\bin\x86\fxc.exe" /T ps_2_b /nologo /E main /Fo obj\%%~nf.cso %%f
