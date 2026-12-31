# Próba na prawdziwym Windowsie (GitHub). Dziecko to prawdziwe zwykłe konto, zalogowane przez Pulpit zdalny do tego samego komputera.
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force win | Out-Null
$setup = (Resolve-Path dist\ParentalControl-Windows.exe).Path
$pub = 'C:\Users\Public\kr'; New-Item -ItemType Directory -Force $pub | Out-Null; Copy-Item tools-ci\* $pub
$client = "$pub\client.exe"; $data = "$env:ProgramData\Paker Parental Control"; $svc = 'PakerParentalControl'
$nrpt = 'HKLM:\SYSTEM\CurrentControlSet\Services\Dnscache\Parameters\DnsPolicyConfig'
$script:bad = 0
function Check($name, $ok, $info = '') {
  if ($ok) { Write-Host "OK   $name" } else { $script:bad++; Write-Host "::error title=$name::$name – $("$info" -replace "`r?`n", ' | ')" }
}
function Ask { $r = & $client @args; ($r -join "`n") }
function Wait-For([scriptblock]$what, $sec = 40) { for ($i = 0; $i -lt $sec; $i++) { if (& $what) { return $true }; Start-Sleep 1 }; $false }
function Dns($n) { Clear-DnsClientCache; try { [bool](Resolve-DnsName $n -Type A -DnsOnly -QuickTimeout -ErrorAction Stop) } catch { $false } }
function Shot($n) {
  Add-Type -AssemblyName System.Windows.Forms, System.Drawing
  $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds; $i = New-Object System.Drawing.Bitmap $b.Width, $b.Height
  try { [System.Drawing.Graphics]::FromImage($i).CopyFromScreen(0, 0, 0, 0, $i.Size); $i.Save("$PWD\win\$n.png") } catch { Write-Host "zrzut $n nieudany" }
}

# ── instalacja ──
$p = Start-Process $setup /S -PassThru -Wait; Check 'instalacja' ($p.ExitCode -eq 0) $p.ExitCode
Check 'usługa działa' (Wait-For { (Get-Service $svc -ErrorAction SilentlyContinue).Status -eq 'Running' } 15)
$plain = 'Zosia-' + [guid]::NewGuid().ToString('N').Substring(0, 12) + '!A1'
New-LocalUser kid -Password (ConvertTo-SecureString $plain -AsPlainText -Force) -PasswordNeverExpires | Out-Null
Add-LocalGroupMember Users kid -ErrorAction SilentlyContinue; Add-LocalGroupMember 'Remote Desktop Users' kid
$kid = (Get-LocalUser kid).SID.Value; $me = [Security.Principal.WindowsIdentity]::GetCurrent().User.Value
Check 'pierwszy PIN' ((Ask SETPIN x 2468) -eq 'OK')
$list = Ask LIST 2468; Check 'lista kont' ($list -match "$kid`t.*`t0`t0" -and $list -match "$me`t.*`t1`t0") $list
$days = (0..6 | ForEach-Object { "day$_=0,1440,60" }) -join '\n'
Check 'konto administratora odrzucone' ((Ask SET 2468 $me "on=1\n$days") -match 'admin')
Check 'zasady dziecka' ((Ask SET 2468 $kid "on=1\n$days\nai=1\nsite=tiktok.com\napp=0,gra.exe") -eq 'OK')
Start-Sleep 4; Check 'u rodzica strony działają' ((Dns tiktok.com) -and (Dns example.com))

$real = try { (Resolve-DnsName pornhub.com -Type A -DnsOnly -ErrorAction Stop).IPAddress -join ',' } catch { 'brak' }

# ── logowanie dziecka ──
Set-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Control\Terminal Server' fDenyTSConnections 0
Set-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Control\Terminal Server\WinStations\RDP-Tcp' UserAuthentication 1
New-Item 'HKCU:\Software\Microsoft\Terminal Server Client' -Force | Out-Null
Set-ItemProperty 'HKCU:\Software\Microsoft\Terminal Server Client' AuthenticationLevelOverride 0 -Type DWord
Start-Service TermService -ErrorAction SilentlyContinue
cmdkey /generic:TERMSRV/127.0.0.2 /user:"$env:COMPUTERNAME\kid" /pass:$plain | Out-Null
function Login { Start-Process mstsc '/v:127.0.0.2 /w:1024 /h:700' }
function KidState { $q = (quser 2>$null) | Where-Object { $_ -match '\bkid\b' }; if ($q -match '\bActive\b') { 'Active' } elseif ($q) { 'Disc' } else { '' } }
Login; $in = Wait-For { (KidState) -eq 'Active' } 90
Check 'dziecko zalogowane' $in (quser 2>&1 | Out-String)
if (-not $in) { Shot 'brak-logowania'; throw 'Bez sesji dziecka dalsze próby nie mają sensu' }

# polecenie wykonane w sesji dziecka, z jego prawami; zwraca wynik
function AsKid($cmd) {
  $out = "$pub\out-$([guid]::NewGuid().ToString('N')).txt"
  $a = New-ScheduledTaskAction -Execute cmd.exe -Argument "/c $cmd > $out 2>&1 & echo KONIEC>> $out"
  $pr = New-ScheduledTaskPrincipal -UserId "$env:COMPUTERNAME\kid" -LogonType Interactive
  $n = "kr$(Get-Random)"; Register-ScheduledTask $n -Action $a -Principal $pr | Out-Null; Start-ScheduledTask $n
  Wait-For { (Test-Path $out) -and ((Get-Content $out -Raw) -match 'KONIEC') } 30 | Out-Null
  Unregister-ScheduledTask $n -Confirm:$false; if (Test-Path $out) { Get-Content $out -Raw } else { '' }
}
function Agent { Get-CimInstance Win32_Process -Filter "Name='ParentalControl.exe'" | Where-Object { $_.CommandLine -match '/agent' } }
Check 'okno dziecka uruchomione' (Wait-For { Agent } 30)
$a1 = (Agent).ProcessId; Stop-Process -Id $a1 -Force; Check 'okno dziecka wraca po zamknięciu' (Wait-For { $x = Agent; $x -and $x.ProcessId -ne $a1 } 20)
$s = AsKid "$client STATUS"; Check 'dziecko widzi swój czas' ($s -match "OK\s+1\s+1\s+3[0-9]{3}") $s
Check 'dziecko nie zmieni PIN-u' ((AsKid "$client SETPIN 0000 9999") -match 'ERR')
Check 'dziecko nie zatrzyma usługi' ((AsKid "sc stop $svc") -match 'denied|FAILED 5')
Check 'dziecko nie zabije usługi' ((AsKid 'taskkill /f /im ParentalControl.exe') -match 'denied' -and (Get-Service $svc).Status -eq 'Running')
Check 'dziecko nie odczyta danych' ((AsKid "type `"$data\main.ini`"") -match 'denied|cannot find')

# ── gry ──
Copy-Item "$pub\gra.exe" "$pub\lekcje.exe"
AsKid "start $pub\gra.exe" | Out-Null; Start-Sleep 6; Check 'gra zamknięta' (-not (Get-Process gra -ErrorAction SilentlyContinue))
AsKid "start $pub\lekcje.exe" | Out-Null; Start-Sleep 6; Check 'gra ze zmienioną nazwą zamknięta' (-not (Get-Process lekcje -ErrorAction SilentlyContinue))
$log = Get-Content "$data\log.txt" -Raw -Encoding UTF8; Check 'usługa zapisała zamknięcie obu' ($log -match 'zamknięto gra.exe' -and $log -match 'zamknięto lekcje.exe') $log
$g = Start-Process "$pub\gra.exe" -PassThru; Start-Sleep 6; Check 'u rodzica ta sama gra działa' (-not $g.HasExited); Stop-Process $g -ErrorAction SilentlyContinue

# ── wspólny filtr z Ochroną AI by Paker ──
$ai = "$nrpt\{7d0c5f1e-3b52-4f0e-9c61-50414b455201}"; $aiDns = '86.54.11.1;86.54.11.201;9.9.9.9'
New-Item $ai -Force | Out-Null; New-ItemProperty $ai Name -PropertyType MultiString -Value @('.') | Out-Null
New-ItemProperty $ai Version -PropertyType DWord -Value 2 | Out-Null; New-ItemProperty $ai ConfigOptions -PropertyType DWord -Value 8 | Out-Null
New-ItemProperty $ai GenericDNSServers -PropertyType String -Value $aiDns | Out-Null
Ask SET 2468 $kid "on=1\n$days\nadult=1\nsite=tiktok.com\napp=0,gra.exe" | Out-Null
Check 'Ochrona AI: filtr dziecka w jej regule' (Wait-For { (Get-ItemProperty $ai).GenericDNSServers -match '86.54.11.12' } 20)
Check 'Ochrona AI: bez drugiej reguły' (-not (Test-Path "$nrpt\{4a2f6c10-91d7-4b8e-a3c5-50414b455212}"))
Check 'Ochrona AI: filtr nie jest zgłaszany jako zajęty' (((Ask INFO 2468 $kid) -split "`n")[10] -eq '0')
Ask SET 2468 $kid "on=1\n$days\nai=1\nsite=tiktok.com\napp=0,gra.exe" | Out-Null
Check 'Ochrona AI: jej filtr wraca' (Wait-For { (Get-ItemProperty $ai).GenericDNSServers -eq $aiDns } 20)
Remove-Item $ai -Recurse -Force; Start-Sleep 5

# ── strony ──
Check 'reguła stron wpisana' (Test-Path $nrpt\*50414b455211*)
foreach ($n in 'tiktok.com', 'www.tiktok.com', 'chatgpt.com', 'claude.ai') { Check "blokada $n" (-not (Dns $n)) }
Check 'inne strony działają' (Dns example.com)
Ask SET 2468 $kid "on=1\n$days\nadult=1\nai=1\nsite=tiktok.com\napp=0,gra.exe" | Out-Null; Start-Sleep 5
$child = try { [bool](Resolve-DnsName example.com -Server 86.54.11.12 -DnsOnly -QuickTimeout -ErrorAction Stop) } catch { $false }
if ($child) { Check 'filtr dzieci: zwykłe strony działają' (Dns example.com); Check 'filtr dzieci: blokada z listy dalej działa' (-not (Dns tiktok.com))
  $f = try { (Resolve-DnsName pornhub.com -Type A -DnsOnly -ErrorAction Stop).IPAddress -join ',' } catch { 'brak' }
  Check 'filtr dzieci: strona 18+ zablokowana' ($real -ne 'brak' -and $f -ne $real) "$f / $real"
} else { Write-Host '::warning::Serwer DNS4EU nie odpowiada z tego komputera, próba filtra 18+ pominięta' }
Ask SET 2468 $kid "on=1\n$days\nai=1\nsite=tiktok.com\napp=0,gra.exe" | Out-Null

# ── czas ──
$t1 = [int]((Ask INFO 2468 $kid) -split "`n")[5]; Start-Sleep 20; $t2 = [int]((Ask INFO 2468 $kid) -split "`n")[5]
Check 'czas liczony' (($t2 - $t1) -ge 15 -and ($t2 - $t1) -le 27) "$t1 -> $t2"
foreach ($v in 'light-pl', 'dark-pl', 'light-de', 'dark-ru', 'light-zh', 'light-fr') {
  $t, $l = $v -split '-'; New-Item 'HKCU:\Software\Paker\ParentalControl' -Force | Out-Null
  Set-ItemProperty 'HKCU:\Software\Paker\ParentalControl' Theme $t; Set-ItemProperty 'HKCU:\Software\Paker\ParentalControl' Lang $l
  New-Item -ItemType Directory -Force "win\$v" | Out-Null
  $x = Start-Process "$env:ProgramFiles\Parental Control by Paker\ParentalControl.exe" "/ekrany `"$PWD\win\$v`" 2468" -PassThru; $x.WaitForExit(30000) | Out-Null
  if (-not $x.HasExited) { $x.Kill() }
  Check "panel $v" ((Get-ChildItem "win\$v\*.bmp").Count -eq 7 -and ([IO.File]::ReadAllBytes("$PWD\win\$v\2.bmp") | Select-Object -Skip 900000 -First 3000 | Measure-Object -Sum).Sum -gt 0)
}
Shot 'dziecko'; Copy-Item "$data\log.txt" win\
Ask ADD 2468 $kid -60 | Out-Null
Start-Sleep 5; Shot 'koniec-czasu'
Check 'po czasie ekran logowania' (Wait-For { (KidState) -eq 'Disc' } 40) (quser 2>&1 | Out-String)
Start-Sleep 5; Check 'po wyjściu dziecka strony wracają' (Dns tiktok.com)
Get-Process mstsc -ErrorAction SilentlyContinue | Stop-Process -Force
Ask ADD 2468 $kid 30 | Out-Null; Login; Check 'po dodaniu czasu dziecko wraca' (Wait-For { (KidState) -eq 'Active' } 60)
Start-Sleep 25; Check 'i nie jest wylogowane' ((KidState) -eq 'Active')

# ── aktualizacja zachowuje zasady ──
$p = Start-Process $setup '/S /CZESC' -PassThru -Wait; Check 'aktualizacja' ($p.ExitCode -eq 0 -and (Wait-For { (Get-Service $svc).Status -eq 'Running' } 15))
Start-Sleep 3; $g = Ask GET 2468 $kid; Check 'część Ochrony AI: bez skrótu' (-not (Get-ChildItem "$env:ProgramData\Microsoft\Windows\Start Menu\Programs" -Filter '*by Paker.lnk'))
Check 'PIN i zasady zostały' ($g -match 'on=1' -and $g -match 'site=tiktok.com') $g
Copy-Item "$data\log.txt" win\ -ErrorAction SilentlyContinue

# ── odinstalowanie ──
$w = New-Object -ComObject WScript.Shell; foreach ($n in 'Nasz', 'Obcy') { $k = $w.CreateShortcut("$env:PUBLIC\Desktop\$n.lnk"); $k.TargetPath = if ($n -eq 'Nasz') { "$env:ProgramFiles\Parental Control by Paker\ParentalControl.exe" } else { "$env:windir\notepad.exe" }; $k.Save() }
$exe = "$env:ProgramFiles\Parental Control by Paker\Odinstaluj.exe"; Start-Process $exe /S -Wait
Check 'usługa usunięta' (Wait-For { -not (Get-Service $svc -ErrorAction SilentlyContinue) } 40)
Start-Sleep 5; Check 'pliki usunięte' (-not (Test-Path (Split-Path $exe)) -and -not (Test-Path $data))
Check 'skróty: nasz usunięty, obcy został' (-not (Test-Path "$env:PUBLIC\Desktop\Nasz.lnk") -and (Test-Path "$env:PUBLIC\Desktop\Obcy.lnk") -and -not (Get-ChildItem "$env:ProgramData\Microsoft\Windows\Start Menu\Programs" -Filter '*by Paker.lnk'))
Check 'reguły stron usunięte' (-not (Test-Path $nrpt\*50414b4552*)); Check 'strony działają po usunięciu' (Dns tiktok.com)
Check 'zasady przeglądarek cofnięte' (-not (Get-ItemProperty 'HKLM:\SOFTWARE\Policies\Google\Chrome' DnsOverHttpsMode -ErrorAction SilentlyContinue))
Get-Process mstsc -ErrorAction SilentlyContinue | Stop-Process -Force
if ($script:bad) { throw "Nieudane próby: $script:bad" }
Write-Host 'Wszystkie próby: OK'
