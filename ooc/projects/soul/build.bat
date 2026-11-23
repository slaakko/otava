@echo off
pushd token
call build.bat
popd
pushd common
call build.bat
popd
pushd cpp
call build.bat
popd
pushd lex
call build.bat
popd
pushd re
call build.bat
popd
pushd ooslg
call build.bat
popd
pushd oospg
call build.bat
popd
