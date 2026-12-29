param([string]$Root = (Split-Path -Parent (Split-Path -Parent $PSScriptRoot)))

# 猫咖小栈·点单系统可视化启动界面：以 screenshots/bg.jpg 为背景，叠加半透明订单卡片
$ErrorActionPreference = 'Stop'

function Get-EnvText([string]$Key, [string]$Fallback = '-') {
    $value = [Environment]::GetEnvironmentVariable($Key)
    if ([string]::IsNullOrWhiteSpace($value)) { return $Fallback }
    return $value
}

try {
    Add-Type -AssemblyName System.Windows.Forms
    Add-Type -AssemblyName System.Drawing

    $rootPath = $Root.TrimEnd('\')
    $bgPath   = Join-Path $rootPath 'screenshots\bg.jpg'
    $exePath  = Join-Path $rootPath 'cpp\bin\CoffeeShopSystem.exe'
    $syncPath = Join-Path $rootPath 'cpp\bin\BatSyncServer.exe'

    $form = New-Object System.Windows.Forms.Form
    $form.Text = '猫咖小栈·点单系统'
    $form.Size = New-Object System.Drawing.Size(920, 600)
    $form.StartPosition = 'CenterScreen'
    $form.FormBorderStyle = 'FixedSingle'
    $form.MaximizeBox = $false
    $form.TopMost = $true
    if (Test-Path -LiteralPath $bgPath) {
        $form.BackgroundImage = [System.Drawing.Image]::FromFile($bgPath)
        $form.BackgroundImageLayout = 'Zoom'
    } else {
        $form.BackColor = [System.Drawing.Color]::FromArgb(247, 241, 232)
    }

    $card = New-Object System.Windows.Forms.Panel
    $card.Location = New-Object System.Drawing.Point(76, 66)
    $card.Size = New-Object System.Drawing.Size(768, 456)
    $card.BackColor = [System.Drawing.Color]::FromArgb(232, 255, 253, 248)
    $form.Controls.Add($card)

    $title = New-Object System.Windows.Forms.Label
    $title.Text = '猫咖小栈 · 点单系统'
    $title.Font = New-Object System.Drawing.Font('微软雅黑', 22, [System.Drawing.FontStyle]::Bold)
    $title.ForeColor = [System.Drawing.Color]::FromArgb(111, 78, 55)
    $title.Location = New-Object System.Drawing.Point(30, 24)
    $title.AutoSize = $true
    $card.Controls.Add($title)

    $sub = New-Object System.Windows.Forms.Label
    $sub.Text = 'MEOW COFFEE · ORDER SYSTEM  ·  C++17 / Qt Widgets'
    $sub.Font = New-Object System.Drawing.Font('微软雅黑', 10)
    $sub.ForeColor = [System.Drawing.Color]::FromArgb(139, 115, 85)
    $sub.Location = New-Object System.Drawing.Point(32, 64)
    $sub.AutoSize = $true
    $card.Controls.Add($sub)

    $rule = New-Object System.Windows.Forms.Label
    $rule.BorderStyle = 'FixedSingle'
    $rule.Location = New-Object System.Drawing.Point(30, 92)
    $rule.Size = New-Object System.Drawing.Size(708, 1)
    $card.Controls.Add($rule)

    $mode = Get-EnvText 'ORDER_MODE' '堂食'
    $table = Get-EnvText 'ORDER_TABLE' ''
    $modeText = if ($mode -eq '桌号' -and $table) { "桌号 $table" } else { $mode }
    $infoText = @(
        '============== 订单信息 ==============',
        "就餐方式 : $modeText",
        "支付方式 : $(Get-EnvText 'ORDER_PAY' '提交后支付')",
        "备注     : $(Get-EnvText 'ORDER_NOTE' '-')",
        '============== 优惠与账单 ==============',
        "优惠策略 : $(Get-EnvText 'ORDER_STRATEGY' '正常价')",
        "可选策略 : 正常价 / 会员价九折 / 时段价同品类第二杯半价",
        "原价     : ¥$(Get-EnvText 'ORDER_SUBTOTAL' '0.00')",
        "已减     : -¥$(Get-EnvText 'ORDER_SAVING' '0.00')",
        "合计     : ¥$(Get-EnvText 'ORDER_TOTAL' '0.00')",
        "同步时间 : $(Get-EnvText 'ORDER_TIME' '-')"
    ) -join "`r`n"

    $info = New-Object System.Windows.Forms.Label
    $info.Text = $infoText
    $info.Font = New-Object System.Drawing.Font('Consolas', 11)
    $info.ForeColor = [System.Drawing.Color]::FromArgb(92, 58, 33)
    $info.Location = New-Object System.Drawing.Point(32, 112)
    $info.Size = New-Object System.Drawing.Size(706, 240)
    $card.Controls.Add($info)

    $btn = New-Object System.Windows.Forms.Button
    $btn.Text = '立即启动点单系统 ▸'
    $btn.FlatStyle = 'Flat'
    $btn.FlatAppearance.BorderSize = 0
    $btn.BackColor = [System.Drawing.Color]::FromArgb(184, 92, 56)
    $btn.ForeColor = [System.Drawing.Color]::White
    $btn.Font = New-Object System.Drawing.Font('微软雅黑', 13, [System.Drawing.FontStyle]::Bold)
    $btn.Location = New-Object System.Drawing.Point(32, 372)
    $btn.Size = New-Object System.Drawing.Size(220, 46)
    $btn.Cursor = 'Hand'
    $card.Controls.Add($btn)

    $countdown = New-Object System.Windows.Forms.Label
    $countdown.Text = '2 秒后自动启动…'
    $countdown.Font = New-Object System.Drawing.Font('微软雅黑', 11)
    $countdown.ForeColor = [System.Drawing.Color]::FromArgb(139, 115, 85)
    $countdown.Location = New-Object System.Drawing.Point(268, 386)
    $countdown.AutoSize = $true
    $card.Controls.Add($countdown)

    $timer = New-Object System.Windows.Forms.Timer
    $timer.Interval = 2200

    $script:started = $false
    $script:form = $form
    $script:timer = $timer
    $script:exePath = $exePath
    $script:syncPath = $syncPath

    function Start-System {
        if ($script:started) { return }
        $script:started = $true
        $script:timer.Stop()
        if (Test-Path -LiteralPath $script:syncPath) {
            Start-Process -FilePath $script:syncPath -WindowStyle Hidden
        }
        if (Test-Path -LiteralPath $script:exePath) {
            Start-Process -FilePath $script:exePath
        }
        $script:form.Close()
    }

    $btn.Add_Click({ Start-System })
    $form.Add_FormClosing({ $script:timer.Stop() })
    $timer.Add_Tick({ Start-System })
    $form.Add_Shown({ $timer.Start() })

    [System.Windows.Forms.Application]::Run($form)
    exit 0
} catch {
    exit 2
}
