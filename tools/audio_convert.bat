
:: Convert all mp3 files in audio folder to .bin using ffmpeg
.\ffmpeg.exe -i ..\audio\sound_collect.mp3 -f s8 -c:a pcm_s8 -ar 16384 -ac 1 ..\data\sound_collect.bin -y
.\ffmpeg.exe -i ..\audio\sound_ding.mp3 -f s8 -c:a pcm_s8 -ar 16384 -ac 1 ..\data\sound_ding.bin -y
.\ffmpeg.exe -i ..\audio\sound_drag.mp3 -f s8 -c:a pcm_s8 -ar 16384 -ac 1 ..\data\sound_drag.bin -y
.\ffmpeg.exe -i ..\audio\sound_explode.mp3 -f s8 -c:a pcm_s8 -ar 16384 -ac 1 ..\data\sound_explode.bin -y
.\ffmpeg.exe -i ..\audio\sound_hit_bad.mp3 -f s8 -c:a pcm_s8 -ar 16384 -ac 1 ..\data\sound_hit_bad.bin -y
.\ffmpeg.exe -i ..\audio\sound_hit_good.mp3 -f s8 -c:a pcm_s8 -ar 16384 -ac 1 ..\data\sound_hit_good.bin -y
.\ffmpeg.exe -i ..\audio\sound_hit_normal.mp3 -f s8 -c:a pcm_s8 -ar 16384 -ac 1 ..\data\sound_hit_normal.bin -y
.\ffmpeg.exe -i ..\audio\sound_hover.mp3 -f s8 -c:a pcm_s8 -ar 16384 -ac 1 ..\data\sound_hover.bin -y
.\ffmpeg.exe -i ..\audio\sound_start.mp3 -f s8 -c:a pcm_s8 -ar 16384 -ac 1 ..\data\sound_start.bin -y
.\ffmpeg.exe -i ..\audio\sound_throw.mp3 -f s8 -c:a pcm_s8 -ar 16384 -ac 1 ..\data\sound_throw.bin -y
.\ffmpeg.exe -i ..\audio\sound_win.mp3 -f s8 -c:a pcm_s8 -ar 16384 -ac 1 ..\data\sound_win.bin -y

