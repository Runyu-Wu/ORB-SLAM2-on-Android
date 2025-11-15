<#
清理被 Windows 锁定导致 :app:mergeDebugResources 无法删除的目录。
使用方法：
  1. 在 PowerShell (项目根) 运行:  powershell -ExecutionPolicy Bypass -File .\scripts\clean-locked-res.ps1
  2. 脚本会尝试：
     - 停止 Gradle Daemon
     - 查找并结束可能占用 build/intermediates 的常见进程 (explorer 索引、adb、java、合并残留) 可选
     - 强制删除指定目录
  3. 之后重新执行  .\gradlew clean :app:assembleDebug

可选参数：
  -Path <string> 指定要删除的资源合并目录 (默认 app/build/intermediates/merged_res_blame_folder)
#>
[CmdletBinding()]
param(
    [string]$Path = 'app/build/intermediates/merged_res_blame_folder'
)

$ErrorActionPreference = 'Stop'
Write-Host "[clean-locked-res] Target path: $Path"

if (-not (Test-Path $Path)) {
    Write-Host "[clean-locked-res] 目录不存在，无需清理。" -ForegroundColor Yellow
    exit 0
}

Write-Host "[clean-locked-res] 停止 Gradle Daemon..." -ForegroundColor Cyan
try { ./gradlew --stop | Out-Null } catch { Write-Host "忽略 gradlew --stop 错误: $_" -ForegroundColor Yellow }

# 尝试移除只读属性（有时解压缩或杀毒会加上）
Get-ChildItem -LiteralPath $Path -Recurse -Force -ErrorAction SilentlyContinue | ForEach-Object {
    try { $_.Attributes = 'Normal' } catch {}
}

function Remove-WithRetry {
    param([string]$Target,[int]$Retry=5,[int]$DelayMs=500)
    for ($i=1; $i -le $Retry; $i++) {
        try {
            if (Test-Path $Target) {
                Remove-Item -LiteralPath $Target -Recurse -Force -ErrorAction Stop
            }
            if (-not (Test-Path $Target)) {
                Write-Host "[clean-locked-res] 删除成功。" -ForegroundColor Green
                return
            }
        } catch {
            Write-Host "[clean-locked-res] 第 $i 次删除失败: $_" -ForegroundColor Yellow
            Start-Sleep -Milliseconds $DelayMs
        }
    }
    throw "仍无法删除 $Target"
}

try {
    Remove-WithRetry -Target $Path
} catch {
    Write-Host "[clean-locked-res] 初次删除失败，尝试查找句柄 (需要 handle.exe 可选)" -ForegroundColor Yellow
    $handleExe = "handle.exe"
    if (Get-Command $handleExe -ErrorAction SilentlyContinue) {
        & $handleExe $Path 2>$null | Select-String -Pattern 'pid:' | ForEach-Object {
            Write-Host "可能占用: $_" -ForegroundColor Magenta
        }
    } else {
        Write-Host "未找到 handle.exe，可从 Sysinternals 下载以深入分析锁。" -ForegroundColor DarkGray
    }
    throw
}

Write-Host "[clean-locked-res] 完成。" -ForegroundColor Green
