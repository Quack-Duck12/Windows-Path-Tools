#include <stdio.h>
#include <stdlib.h>

int main(void) {
    const char *cmd =
        "pwsh -NoProfile -NonInteractive -ExecutionPolicy Bypass -Command \""
        /* 1. Clear temp folders (locked/in-use files are skipped silently) */
        "Write-Host 'Clearing temp files...'; "
        "@($env:TEMP, (Join-Path $env:SystemRoot 'Temp')) | Select-Object -Unique | "
        "ForEach-Object { "
        "  Get-ChildItem -LiteralPath $_ -Force -ErrorAction SilentlyContinue | "
        "  Remove-Item -Recurse -Force -ErrorAction SilentlyContinue "
        "}; "
        /* 2. Upgrade everything */
        "Write-Host 'Running winget upgrade...'; "
        "winget upgrade --all --silent --include-unknown "
        "--accept-package-agreements --accept-source-agreements "
        "--disable-interactivity; "
        "exit $LASTEXITCODE\"";

    int rc = system(cmd);
    printf("Done. Exit code: %d\n", rc);
    return rc;
}