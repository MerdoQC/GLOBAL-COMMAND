$port = 8765
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$mime = @{ '.html'='text/html; charset=utf-8'; '.js'='application/javascript'; '.glb'='model/gltf-binary'; '.gltf'='model/gltf+json'; '.jpg'='image/jpeg'; '.png'='image/png'; '.json'='application/json'; '.bin'='application/octet-stream'; '.wav'='audio/wav'; '.mp3'='audio/mpeg' }
$l = New-Object System.Net.HttpListener
$l.Prefixes.Add("http://localhost:$port/")
try { $l.Start() } catch { Write-Host "Port $port kullanimda olabilir: $_"; Read-Host "Kapatmak icin Enter"; exit }
Write-Host "Oyun calisiyor: http://localhost:$port/  (kapatmak icin bu pencereyi kapat)"
Start-Process "http://localhost:$port/"
while ($l.IsListening) {
  $c = $l.GetContext()
  try {
    $rel = [Uri]::UnescapeDataString($c.Request.Url.AbsolutePath.TrimStart('/'))
    if ($rel -eq '') { $rel = 'index.html' }
    $f = [IO.Path]::GetFullPath((Join-Path $root $rel))
    if ($f.StartsWith($root) -and (Test-Path $f -PathType Leaf)) {
      $b = [IO.File]::ReadAllBytes($f)
      $ext = [IO.Path]::GetExtension($f).ToLower()
      $c.Response.ContentType = $(if ($mime.ContainsKey($ext)) { $mime[$ext] } else { 'application/octet-stream' })
      $c.Response.ContentLength64 = $b.Length
      $c.Response.OutputStream.Write($b, 0, $b.Length)
    } else { $c.Response.StatusCode = 404 }
  } catch { }
  $c.Response.Close()
}
