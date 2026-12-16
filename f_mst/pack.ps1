# Run only on a prepared submission directory, never on a development checkout.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidatePattern('^[0-9]+$')][string]$Group,
    [Parameter(Mandatory)][ValidateNotNullOrEmpty()][string]$Site,
    [Parameter(Mandatory)][string]$Staging
)

$ErrorActionPreference = 'Stop'
if ($Site.IndexOfAny([IO.Path]::GetInvalidFileNameChars()) -ge 0 -or !$Site.Trim()) {
    throw 'Invalid site name.'
}
$folder = Get-Item -LiteralPath $Staging
if (!$folder.PSIsContainer -or !$folder.Parent -or
    (Test-Path -LiteralPath (Join-Path $folder.FullName '.git'))) {
    throw 'Use a dedicated submission folder without .git.'
}
$readme = "${Group}_readme.doc"
if (!(Test-Path -LiteralPath (Join-Path $folder.FullName $readme) -PathType Leaf)) {
    throw "Missing $readme in the submission folder."
}
$files = @(Get-ChildItem -LiteralPath $folder.FullName -File -Force -Recurse)
if ($files.Count -lt 2) { throw 'Include the program and its documentation.' }

Add-Type -AssemblyName System.IO.Compression.FileSystem
$name = "DS_${Group}_${Site}"
$target = Join-Path $folder.Parent.FullName "$name.zip"
if (Test-Path -LiteralPath $target) { throw "Archive exists already: $target" }
[IO.Compression.ZipFile]::CreateFromDirectory($folder.FullName, $target)
$zip = [IO.Compression.ZipFile]::OpenRead($target)
try {
    $entries = @($zip.Entries | Where-Object { $_.Name })
    if ($entries.Count -ne $files.Count -or $entries.FullName -notcontains $readme) {
        throw 'Archive verification failed.'
    }
    Write-Output "Created $target ($($entries.Count) files)"
    Write-Output "Subject: $name"
    Write-Output 'Extract and run it in a clean folder before sending. No email was sent.'
} finally {
    $zip.Dispose()
}
