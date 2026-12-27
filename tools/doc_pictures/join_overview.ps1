# Joins the overview video's scenes (docs/videos.md) into build\doc_pictures\out\overview.mp4. Run
# tools\doc_pictures\run.ps1 for the overview-* scripts first. ASCII only: Windows PowerShell 5.1.
#
#   -GameShot FILE   the owner's recording of a message arriving in chat (3838 x 2158, chat at the bottom left).
#                    Its sound is dropped and the character's name is blurred. The numbers below belong to the
#                    recording of 2026-12-27: check the name is covered on every frame of another one.
#                    Without it a card holds its place: never publish that video.
param([string]$GameShot)
$ErrorActionPreference = 'Stop'
$out = Join-Path $PSScriptRoot '..\..\build\doc_pictures\out'
function Invoke-Ffmpeg([string[]]$Arguments)
{
    & ffmpeg -v error -y @Arguments
    if ($LASTEXITCODE -ne 0) { throw "ffmpeg failed ($LASTEXITCODE)" }
}
$code = '-c:v', 'libx264', '-preset', 'medium', '-crf', '17', '-pix_fmt', 'yuv420p', '-an', '-movflags', '+faststart'

Push-Location $out
try
{
    $game = 'overview-5-game.mp4'
    if ($GameShot)
    {
        # The chat and the character, then closer to the chat. The last picture stays for the reading time.
        # The caption goes to the top: the chat is at the bottom.
        $z = 'min(1,max(0,(on-54)/30))'
        $z = "(3*pow($z,2)-2*pow($z,3))"
        $filter = "[0:v]trim=start=1,setpts=PTS-STARTPTS,fps=30,crop=3836:2156:0:0,split[a][b];" +
            "[b]crop=226:76:211:1974,boxblur=16:3[name];[a][name]overlay=211:1974," +
            "tpad=stop_mode=clone:stop_duration=4,trim=duration=6.5," +
            "zoompan=z='1.7155+1.4812*$z':x=0:y='ih-ih/zoom':d=1:s=1920x1080:fps=30[g];" +
            "[1:v]crop=BOXW:BOXH:BOXX:BOXY,format=yuva420p,loop=-1:1,setpts=N/30/TB[c];" +
            "[g][c]overlay=(W-w)/2:48:shortest=1,format=yuv420p[v]"
        # The caption's box, from its script: 26 px high text at scale 2, 36 from the bottom, 10 and 20 around it.
        $filter = $filter.Replace('BOXW', '622').Replace('BOXH', '92').Replace('BOXX', '649').Replace('BOXY', '936')
        $game = 'overview-5-shot.mp4'
        Invoke-Ffmpeg (@('-i', $GameShot, '-i', 'overview-5-caption.mp4', '-filter_complex', $filter, '-map', '[v]') + $code + $game)
    }
    $scenes = 'overview-1-title.mp4', 'overview-2-library.mp4', 'overview-3-macro.mp4', 'overview-4-send.mp4', 'overview-4b-button.mp4',
        $game, 'overview-6-chain.mp4', 'overview-7-scheduled.mp4', 'overview-8-packs.mp4', 'overview-9-end.mp4'

    $fade = 0.4
    $inputs = @(); $graph = ''; $at = 0.0; $last = '[0:v]'
    for ($i = 0; $i -lt $scenes.Count; ++$i)
    {
        $inputs += '-i', $scenes[$i]
        $long = [double]::Parse((& ffprobe -v error -show_entries format=duration -of csv=p=0 $scenes[$i]), [cultureinfo]::InvariantCulture)
        if ($i -gt 0)
        {
            $offset = ($at - $fade).ToString('0.###', [cultureinfo]::InvariantCulture)
            $graph += "$($last)[$($i):v]xfade=transition=fade:duration=0.4:offset=$($offset)[x$i];"
            $last = "[x$i]"
            $at -= $fade
        }
        $at += $long
    }
    $end = ($at - 0.6).ToString('0.###', [cultureinfo]::InvariantCulture)
    $graph += "$($last)fade=in:d=0.4,fade=out:st=$($end):d=0.6[v]"
    Invoke-Ffmpeg ($inputs + '-filter_complex', $graph, '-map', '[v]' + $code + 'overview.mp4')
    "overview.mp4: {0:0.0} seconds{1}" -f $at, $(if ($GameShot) { '' } else { ', WITHOUT the game shot: never publish it' })
}
finally { Pop-Location }
