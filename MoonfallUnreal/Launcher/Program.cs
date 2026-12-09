using System.Diagnostics;
using System.Drawing;
using System.Windows.Forms;

namespace MoonfallLauncher;
internal static class Program
{
    [STAThread]
    static void Main(string[] args)
    {
        if (args.Length == 1 && args[0] == "--check-install")
        {
            Environment.ExitCode = LaunchWindow.HasGameFiles(AppContext.BaseDirectory) ? 0 : 2;
            return;
        }
        if (args.Length == 1 && args[0] == "--test-local-ai")
        {
            Environment.ExitCode = LocalAiSetup.SelfTest() ? 0 : 3;
            return;
        }
        ApplicationConfiguration.Initialize();
        if (args.Length == 1 && args[0] == "--local-ai-setup")
            Application.Run(new LocalAiSetup());
        else Application.Run(new LaunchWindow());
    }
}

internal sealed class LaunchWindow : Form
{
    private readonly Label status;
    private readonly Button play;
    private readonly ComboBox rendererChoice;
    private readonly Button updates;
    private readonly ProgressBar downloadProgress;
    private readonly Button cancelDownload;
    private CancellationTokenSource? downloadCancellation;
    private bool updateCheckRunning;
    private bool launchInProgress;
    private bool closeAfterDownload;
    private readonly string gamePath = Path.Combine(AppContext.BaseDirectory, "MoonfallUnreal.exe");
    internal LaunchWindow()
    {
        Text = "Moonfall | Launcher";
        ClientSize = new Size(860, 600);
        MinimumSize = new Size(760, 550);
        BackColor = Color.FromArgb(17, 14, 30);
        ForeColor = Color.WhiteSmoke;
        Font = new Font("Segoe UI", 11);
        StartPosition = FormStartPosition.CenterScreen;
        FormBorderStyle = FormBorderStyle.Sizable;
        MaximizeBox = true;

        var title = new Label { Text = "MOONFALL", Font = new Font("Segoe UI", 34, FontStyle.Bold),
            ForeColor = Color.FromArgb(230, 139, 210), TextAlign = ContentAlignment.MiddleCenter,
            Bounds = new Rectangle(120, 335, 620, 74), Anchor = AnchorStyles.Bottom | AnchorStyles.Left | AnchorStyles.Right };
        var subtitle = new Label { Text = "UNREAL ENGINE EDITION", TextAlign = ContentAlignment.MiddleCenter,
            ForeColor = Color.FromArgb(174, 173, 204), Bounds = new Rectangle(120, 401, 620, 30), Anchor = AnchorStyles.Bottom | AnchorStyles.Left | AnchorStyles.Right };
        play = new Button { Text = "PLAY", Bounds = new Rectangle(315, 447, 230, 58), Anchor = AnchorStyles.Bottom,
            BackColor = Color.FromArgb(96, 42, 128), ForeColor = Color.White,
            FlatStyle = FlatStyle.Flat, TabIndex = 0 };
        play.FlatAppearance.BorderSize = 0;
        play.AccessibleName = "Play Moonfall";
        play.AccessibleDescription = "Launch the installed Moonfall Unreal game";
        play.Click += (_, _) => LaunchGame();
        var rendererLabel = new Label {
            Text = "GRAPHICS API", Bounds = new Rectangle(25, 433, 225, 23),
            Anchor = AnchorStyles.Bottom | AnchorStyles.Left,
            ForeColor = Color.FromArgb(203, 199, 232)
        };
        rendererChoice = new ComboBox {
            DropDownStyle = ComboBoxStyle.DropDownList,
            Bounds = new Rectangle(25, 462, 220, 32),
            Anchor = AnchorStyles.Bottom | AnchorStyles.Left,
            BackColor = Color.FromArgb(49, 35, 68),
            ForeColor = Color.WhiteSmoke,
            TabIndex = 1,
            AccessibleName = "Moonfall graphics renderer",
            AccessibleDescription = "Choose DirectX 12 or DirectX 11 before launching."
        };
        rendererChoice.Items.AddRange(["DirectX 12 (recommended)", "DirectX 11 (compatibility)"]);
        rendererChoice.SelectedIndex = 0;
        status = new Label { Bounds = new Rectangle(125, 515, 610, 25), Anchor = AnchorStyles.Bottom | AnchorStyles.Left | AnchorStyles.Right,
            TextAlign = ContentAlignment.MiddleCenter, ForeColor = Color.FromArgb(198, 196, 222) };
        var exit = new Button { Text = "Exit", Bounds = new Rectangle(745, 562, 95, 28), Anchor = AnchorStyles.Bottom | AnchorStyles.Right,
            FlatStyle = FlatStyle.Flat, ForeColor = Color.Gainsboro, BackColor = BackColor, TabIndex = 8 };
        exit.Click += (_, _) => Close();
        var folder = new Button { Text = "GAME FOLDER", Bounds = new Rectangle(22, 562, 160, 28),
            Anchor = AnchorStyles.Bottom | AnchorStyles.Left, FlatStyle = FlatStyle.Flat,
            ForeColor = Color.WhiteSmoke, BackColor = Color.FromArgb(49, 35, 68), TabIndex = 2 };
        folder.Click += (_, _) => OpenFolder();
        var retry = new Button { Text = "CHECK FILES", Bounds = new Rectangle(190, 562, 160, 28),
            Anchor = AnchorStyles.Bottom | AnchorStyles.Left, FlatStyle = FlatStyle.Flat,
            ForeColor = Color.WhiteSmoke, BackColor = Color.FromArgb(49, 35, 68), TabIndex = 3 };
        retry.Click += (_, _) => UpdateStatus();
        var help = new Button { Text = "HELP", Bounds = new Rectangle(358, 562, 95, 28),
            Anchor = AnchorStyles.Bottom | AnchorStyles.Left, FlatStyle = FlatStyle.Flat,
            ForeColor = Color.WhiteSmoke, BackColor = Color.FromArgb(49, 35, 68), TabIndex = 4 };
        help.Click += (_, _) => MessageBox.Show(this,
            "Moonfall must be installed as a complete Unreal package.\n" +
            "Use CHECK FILES or F5 to refresh installation status.\n" +
            "Use GAME FOLDER to inspect the files.\n" +
            "If files are missing, reinstall the complete game.\n" +
            "Choose DirectX 11 in GRAPHICS API if DirectX 12 fails.\n" +
            "Settings and gameplay controls are inside Moonfall.",
            "Moonfall Help", MessageBoxButtons.OK, MessageBoxIcon.Information);
        var logs = new Button { Text = "GAME LOGS", Bounds = new Rectangle(461, 562, 160, 28),
            Anchor = AnchorStyles.Bottom | AnchorStyles.Left, FlatStyle = FlatStyle.Flat,
            ForeColor = Color.WhiteSmoke, BackColor = Color.FromArgb(49, 35, 68), TabIndex = 5 };
        logs.Click += (_, _) => OpenLogs();
        folder.AccessibleName = "Open Moonfall installation folder";
        retry.AccessibleName = "Check Moonfall installation files";
        retry.AccessibleDescription = "Refresh installation status. Keyboard shortcut F5.";
        help.AccessibleName = "Show Moonfall launcher help";
        logs.AccessibleName = "Open Moonfall game logs";
        exit.AccessibleName = "Exit Moonfall launcher";
        status.AccessibleName = "Moonfall installation status";
        updates = new Button { Text = "UPDATES", Bounds = new Rectangle(629, 562, 108, 28),
            Anchor = AnchorStyles.Bottom | AnchorStyles.Right, FlatStyle = FlatStyle.Flat,
            ForeColor = Color.WhiteSmoke, BackColor = Color.FromArgb(49, 35, 68), TabIndex = 6,
            AccessibleName = "Check for Moonfall updates" };
        updates.Click += async (_, _) => await CheckUpdatesAsync(false);
        downloadProgress = new ProgressBar { Bounds = new Rectangle(125, 543, 490, 11),
            Anchor = AnchorStyles.Bottom | AnchorStyles.Left | AnchorStyles.Right,
            Minimum = 0, Maximum = 100, Visible = false, Style = ProgressBarStyle.Continuous,
            AccessibleName = "Moonfall update download progress" };
        cancelDownload = new Button { Text = "CANCEL", Bounds = new Rectangle(621, 533, 110, 25),
            Anchor = AnchorStyles.Bottom | AnchorStyles.Right, Visible = false,
            AccessibleName = "Cancel Moonfall update download", TabIndex = 7 };
        cancelDownload.Click += (_, _) => downloadCancellation?.Cancel();
        var localAi = new Button { Text = "LOCAL NPC AI", Bounds = new Rectangle(655, 447, 180, 58),
            Anchor = AnchorStyles.Bottom | AnchorStyles.Right, FlatStyle = FlatStyle.Flat,
            ForeColor = Color.WhiteSmoke, BackColor = Color.FromArgb(49, 35, 68), TabIndex = 9,
            AccessibleName = "Set up local NPC AI", AccessibleDescription = "Check or download the offline dialogue model without an API key" };
        localAi.Click += (_, _) => { using var dialog = new LocalAiSetup(); dialog.ShowDialog(this); };
        Controls.AddRange([localAi, title, subtitle, play, rendererLabel, rendererChoice, status, exit, folder, retry, help, logs, updates, downloadProgress, cancelDownload]);
        rendererChoice.SelectedIndexChanged += (_, _) => UpdateStatus();
        KeyPreview = true;
        KeyDown += (_, e) => { if (e.KeyCode == Keys.F5) { UpdateStatus(); e.Handled = true; } };
        AcceptButton = play;
        DoubleBuffered = true;
        Resize += (_, _) => Invalidate();
        UpdateStatus();
    }
    protected override void OnShown(EventArgs e)
    {
        base.OnShown(e);
        play.Focus();
        _ = CheckUpdatesAsync(true);
    }
    protected override void OnFormClosing(FormClosingEventArgs e)
    {
        base.OnFormClosing(e);
        if (!e.Cancel && downloadCancellation is not null)
        {
            // Keep the UI message loop alive until the canceled download cleans up.
            e.Cancel = true;
            closeAfterDownload = true;
            downloadCancellation.Cancel();
        }
    }
    protected override void OnPaintBackground(PaintEventArgs e)
    {
        base.OnPaintBackground(e);
        var g = e.Graphics;
        g.SmoothingMode = System.Drawing.Drawing2D.SmoothingMode.AntiAlias;
        var width = ClientSize.Width;
        var artHeight = Math.Max(280, ClientSize.Height - 265);
        using var sky = new System.Drawing.Drawing2D.LinearGradientBrush(
            new Rectangle(0, 0, width, artHeight),
            Color.FromArgb(13, 12, 34), Color.FromArgb(60, 23, 70), 90f);
        g.FillRectangle(sky, new Rectangle(0, 0, width, artHeight));
        var stars = new Random(2207);
        using var star = new SolidBrush(Color.FromArgb(170, 207, 181, 241));
        for (var i = 0; i < 80; ++i)
        {
            float x = stars.Next(ClientSize.Width), y = stars.Next(artHeight);
            float size = stars.Next(1, 4);
            g.FillEllipse(star, x, y, size, size);
        }
        using var glow = new SolidBrush(Color.FromArgb(42, 239, 80, 183));
        using var outerGlow = new SolidBrush(Color.FromArgb(24, 250, 73, 193));
        using var moon = new SolidBrush(Color.FromArgb(242, 101, 162));
        using var moonCore = new SolidBrush(Color.FromArgb(242, 154, 195));
        var cx = width / 2;
        g.FillEllipse(outerGlow, cx-122, 18, 244, 244);
        g.FillEllipse(glow, cx-98, 42, 196, 196);
        g.FillEllipse(moon, cx-73, 62, 146, 146);
        g.FillEllipse(moonCore, cx-52, 81, 95, 95);
        using var crater = new SolidBrush(Color.FromArgb(38, 89, 35, 95));
        g.FillEllipse(crater, cx-41, 111, 29, 21);
        g.FillEllipse(crater, cx+6, 138, 17, 13);
        g.FillEllipse(crater, cx-8, 87, 22, 17);
        var mountains = new[] {
            new Point(0, artHeight-28), new Point(width/8, artHeight-106),
            new Point(width/5, artHeight-41), new Point(width/3, artHeight-113),
            new Point(width/2, artHeight-30), new Point(width*2/3, artHeight-118),
            new Point(width*4/5, artHeight-47), new Point(width*9/10, artHeight-102),
            new Point(width, artHeight-26), new Point(width, artHeight+5),
            new Point(0, artHeight+5)
        };
        using var ridge = new SolidBrush(Color.FromArgb(24, 18, 44));
        g.FillPolygon(ridge, mountains);
        using var horizon = new Pen(Color.FromArgb(135, 190, 67, 156), 2);
        g.DrawLine(horizon, 0, artHeight, width, artHeight);
    }
    internal static bool HasGameFiles(string directory)
    {
        try
        {
            var game = new FileInfo(Path.Combine(directory, "MoonfallUnreal.exe"));
            var paks = Path.Combine(directory, "MoonfallUnreal", "Content", "Paks");
            if (!game.Exists || game.Length == 0 ||
                !Directory.Exists(Path.Combine(directory, "Engine")) ||
                !Directory.Exists(paks)) return false;
            // Match the packaging gate: actual nonempty cooked archives, not
            // a log file or arbitrary placeholder in the project directory.
            bool Nonempty(string path) => File.Exists(path) && new FileInfo(path).Length > 0;
            return Directory.EnumerateFiles(paks, "*.pak", SearchOption.AllDirectories).Any(Nonempty) ||
                Directory.EnumerateFiles(paks, "*.utoc", SearchOption.AllDirectories)
                    .Any(index => Nonempty(index) && Nonempty(Path.ChangeExtension(index, ".ucas")));
        }
        catch (IOException) { return false; }
        catch (UnauthorizedAccessException) { return false; }
    }

    private async Task CheckUpdatesAsync(bool automatic)
    {
        if (IsDisposed || Disposing || updateCheckRunning || launchInProgress) return;
        updateCheckRunning = true;
        updates.Enabled = false;
        string? pendingInstaller = null;
        bool userAcceptedUpdate = false;
        bool acceptProgress = false;
        try
        {
            var available = await MoonfallUpdates.CheckAsync();
            if (IsDisposed || Disposing || launchInProgress) return;
            if (available is null)
            {
                if (!automatic) MessageBox.Show(this,
                    "No compatible verified Unreal installer update is available. Check GitHub Releases for details.",
                    "Moonfall Updates", MessageBoxButtons.OK, MessageBoxIcon.Information);
                return;
            }
            var choice = MessageBox.Show(this,
                $"Moonfall {available.Version} is available. Download its SHA-256 verified Windows installer?",
                "Moonfall Update Available", MessageBoxButtons.YesNo, MessageBoxIcon.Question);
            if (choice != DialogResult.Yes) return;
            if (IsDisposed || Disposing || launchInProgress) return;
            userAcceptedUpdate = true;
            using var cancellation = new CancellationTokenSource();
            downloadCancellation = cancellation;
            play.Enabled = false;
            rendererChoice.Enabled = false;
            updates.Text = "DOWNLOADING";
            downloadProgress.Value = 0;
            downloadProgress.Visible = true;
            cancelDownload.Visible = true;
            status.Text = "Downloading update...";
            acceptProgress = true;
            var progress = new Progress<long>(bytes =>
            {
                if (!acceptProgress || IsDisposed || Disposing || downloadCancellation != cancellation || cancellation.IsCancellationRequested) return;
                var percentage = (int)Math.Clamp(bytes * 100.0 / Math.Max(1, available.Size), 0, 100);
                downloadProgress.Value = percentage;
                status.Text = $"Downloading update: {percentage}% ({bytes / (1024.0 * 1024.0):F1} MiB)";
            });
            pendingInstaller = await MoonfallUpdates.DownloadVerifiedAsync(available, progress, cancellation.Token);
            acceptProgress = false;
            cancellation.Token.ThrowIfCancellationRequested();
            if (!IsDisposed) status.Text = "Update verified. Ready to install.";
            if (IsDisposed || Disposing) return;
            var install = MessageBox.Show(this,
                "Update downloaded and SHA-256 verified. Close Moonfall before running setup. Start the installer now?",
                "Install Moonfall Update", MessageBoxButtons.YesNo, MessageBoxIcon.Question);
            if (install != DialogResult.Yes || IsDisposed || Disposing) return;
            cancellation.Token.ThrowIfCancellationRequested();
            using var process = Process.Start(new ProcessStartInfo(pendingInstaller) { UseShellExecute = true });
            if (process is null) throw new InvalidOperationException("Windows did not start setup.");
            pendingInstaller = null; // Setup now owns the verified installer.
            downloadCancellation = null;
            Close();
        }
        catch (OperationCanceledException)
        {
            if (!IsDisposed) status.Text = "Update download canceled. No installer was run.";
        }
        catch (Exception ex)
        {
            if ((!automatic || userAcceptedUpdate) && !IsDisposed && !Disposing)
                MessageBox.Show(this, "Unable to check or download updates: " + ex.Message,
                    "Moonfall Updates", MessageBoxButtons.OK, MessageBoxIcon.Warning);
        }
        finally
        {
            acceptProgress = false;
            downloadCancellation = null;
            if (pendingInstaller is not null)
            {
                try { File.Delete(pendingInstaller); }
                catch (IOException) { }
                catch (UnauthorizedAccessException) { }
            }
            updateCheckRunning = false;
            if (!IsDisposed && !Disposing)
            {
                updates.Enabled = !launchInProgress;
                updates.Text = "UPDATES";
                cancelDownload.Visible = false;
                downloadProgress.Visible = false;
                rendererChoice.Enabled = !launchInProgress;
                play.Enabled = !launchInProgress && HasGameFiles(AppContext.BaseDirectory);
                if (closeAfterDownload) Close();
            }
        }
    }

    private void UpdateStatus()
    {
        bool ready = HasGameFiles(AppContext.BaseDirectory);
        bool busy = launchInProgress || downloadCancellation is not null;
        play.Enabled = ready && !busy;
        rendererChoice.Enabled = !busy;
        if (busy) return; // F5 must not overwrite download/launch state.
        play.AccessibleDescription = ready ? "Launch Moonfall" : "Unavailable until all required game files are present";
        status.Text = ready ? (rendererChoice.SelectedIndex == 1 ? "Ready: DirectX 11 compatibility mode." : "Ready: DirectX 12 (recommended).") :
            !File.Exists(gamePath) ? "Game executable missing. Reinstall the complete package." :
            !Directory.Exists(Path.Combine(AppContext.BaseDirectory, "Engine")) ? "Unreal runtime folder missing. Reinstall Moonfall." :
            "Cooked game content missing. Reinstall the complete package.";
    }
    private void OpenLogs()
    {
        var logs = Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
            "MoonfallUnreal", "Saved", "Logs");
        if (!Directory.Exists(logs))
        {
            MessageBox.Show(this, "No game logs have been created yet. Start the packaged game first.",
                "Game Logs", MessageBoxButtons.OK, MessageBoxIcon.Information);
            return;
        }
        try { Process.Start(new ProcessStartInfo("explorer.exe", logs) { UseShellExecute = true }); }
        catch (Exception ex) { MessageBox.Show(this, ex.Message, "Could not open logs", MessageBoxButtons.OK, MessageBoxIcon.Warning); }
    }
    private void OpenFolder()
    {
        try { Process.Start(new ProcessStartInfo("explorer.exe", AppContext.BaseDirectory) { UseShellExecute = true }); }
        catch (Exception ex) { MessageBox.Show(this, ex.Message, "Could not open folder", MessageBoxButtons.OK, MessageBoxIcon.Warning); }
    }
    private void LaunchGame()
    {
        UpdateStatus();
        if (!play.Enabled || launchInProgress || downloadCancellation is not null) return;
        launchInProgress = true;
        play.Enabled = false;
        rendererChoice.Enabled = false;
        updates.Enabled = false;
        try
        {
            using var process = Process.Start(new ProcessStartInfo(gamePath) {
                WorkingDirectory = AppContext.BaseDirectory,
                Arguments = (rendererChoice.SelectedIndex == 1 ? "-dx11" : "-dx12") + " " + LocalAiSetup.ProfileArgument(LocalAiSetup.ReadProfile()),
                UseShellExecute = true
            });
            if (process == null) throw new InvalidOperationException("Windows did not start the game process.");
            Close();
        }
        catch (Exception ex)
        {
            MessageBox.Show(this, "Could not start Moonfall:\n" + ex.Message,
                "Launch failed", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
        finally
        {
            launchInProgress = false;
            if (!IsDisposed && !Disposing)
            {
                updates.Enabled = !updateCheckRunning;
                UpdateStatus();
            }
        }
    }
}
