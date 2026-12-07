@echo off
nasm -f bin -I src\ src\main.asm -o MARIO.COM
if errorlevel 1 goto fail
echo Built MARIO.COM successfully.
goto end
:fail
echo Build failed.
:end
