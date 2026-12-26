@echo off

set "hash=%1"
if not defined hash set "hash=build\hash_ch"

set "name=%2"
if not defined name set "name=bench\test_results.txt"

ctime -begin bench.ctm

echo Words > %name%
%hash% data\dic_common_words.txt >> %name%

echo( >> %name%
echo Win32 >> %name%
%hash% data\dic_win32.txt >> %name%

echo( >> %name%
echo Numbers >> %name%
%hash% data\dic_numbers.txt >> %name%

echo( >> %name%
echo Prefix >> %name%
%hash% data\dic_prefix.txt >> %name%

echo( >> %name%
echo Postfix >> %name%
%hash% data\dic_postfix.txt >> %name%

echo( >> %name%
echo Variables >> %name%
%hash% data\dic_variables.txt >> %name%

echo( >> %name%
echo Sonnets >> %name%
%hash% data\dic_Shakespeare.txt >> %name%

echo( >> %name%
echo UTF-8 >> %name%
%hash% data\dic_fr.txt >> %name%

echo( >> %name%
echo IPv4 >> %name%
%hash% data\dic_ip.txt /ip >> %name%

echo( >> %name%
echo Wikipedia-En >> %name%
%hash% data\wikipedia-en-html.tar.txt >> %name%

echo( >> %name%
echo Wikipedia-De >> %name%
%hash% data\wikipedia-de-html.tar.txt >> %name%

ctime -end bench.ctm