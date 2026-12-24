set TWC=C:\Program Files\TWC
set TWC_PIPELINE=%TWC%\I2JrPipeline
cd %TWC_PIPELINE%
set path=C:\Program Files\TWC\TwcGstSdk\bin;C:\Program Files\TWC\I2JrPipeline;%WINDIR%

set GST_DEBUG_DUMP_DOT_DIR=.
set _NO_DEBUG_HEAP=1

I2JPipeline.exe --include=startup_Xd.cfg
pause
