using System.Diagnostics;
using System.Drawing;
using System.Net.Http;
using System.Text;
using System.Text.Json;
using System.Windows.Forms;

namespace MoonfallLauncher;

// Explicit user-approved setup. Never send dialogue or credentials to a remote service.
internal sealed class LocalAiSetup : Form
{
    private const string Model = "gemma3:4b";
    private static readonly HttpClient Local = new(new HttpClientHandler {
        UseProxy = false, AllowAutoRedirect = false, UseCookies = false, UseDefaultCredentials = false
    }) { BaseAddress = new Uri("http://127.0.0.1:11434/"), Timeout = System.Threading.Timeout.InfiniteTimeSpan,
        MaxResponseContentBufferSize = 1024 * 1024 };
    private readonly Label state;
    private readonly Button check, install, download, test, cancel;
    private bool installing;
    private CancellationTokenSource? pending;
    internal LocalAiSetup()
    {
        Text = "Moonfall | Local NPC AI";
        ClientSize = new Size(680, 460);
        MinimumSize = new Size(600, 460);
        StartPosition = FormStartPosition.CenterParent;
        Font = new Font("Segoe UI", 11);
        var layout = new TableLayoutPanel { Dock = DockStyle.Fill, Padding = new Padding(18),
            ColumnCount = 1, RowCount = 7 };
        layout.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
        layout.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
        for (int i=0; i<6; i++) layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 45));
        state = new Label { Dock = DockStyle.Fill, AccessibleName = "Local AI readiness",
            Text = "No API key required. Setup downloads several GB once; keep Ollama running locally. " +
            "Disable Ollama cloud features for offline use. Moonfall remains playable without this setup." };
        check = MakeButton("CHECK LOCAL AI", 0);
        install = MakeButton("INSTALL LOCAL AI RUNTIME", 1);
        download = MakeButton("DOWNLOAD GEMMA MODEL", 2);
        test = MakeButton("TEST LOCAL AI RESPONSE", 3);
        cancel = MakeButton("CANCEL CHECK / DOWNLOAD", 4);
        cancel.Enabled = false;
        var close = MakeButton("CLOSE", 5);
        close.Click += (_, _) => Close();
        check.Click += async (_, _) => await RunAsync(false);
        install.Click += async (_, _) => await InstallRuntimeAsync();
        test.Click += async (_, _) => await TestResponseAsync();
        download.Click += async (_, _) => {
            if (MessageBox.Show(this, "Download the local Gemma model? This requires internet and several GB of disk space. " +
                "No API key is needed. Cancel stops Moonfall waiting; Ollama may continue its download.",
                "Local model download", MessageBoxButtons.YesNo, MessageBoxIcon.Question) == DialogResult.Yes)
                await RunAsync(true);
        };
        cancel.Click += (_, _) => pending?.Cancel();
        layout.Controls.Add(state,0,0);
        layout.Controls.Add(check,0,1);
        layout.Controls.Add(install,0,2);
        layout.Controls.Add(download,0,3);
        layout.Controls.Add(test,0,4);
        layout.Controls.Add(cancel,0,5);
        layout.Controls.Add(close,0,6);
        Controls.Add(layout);
        AcceptButton = check;
        Shown += async (_, _) => await RunAsync(false);
    }

    private static Button MakeButton(string text, int index) => new() {
        Text = text, AccessibleName = text, Dock = DockStyle.Fill, TabIndex = index,
        Margin = new Padding(0,3,0,3)
    };
    // Resolve the Windows App Installer execution alias, never search the game
    // directory or a caller-controlled PATH for a similarly named executable.
    private static string WingetPath() => Path.Combine(
        Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
        "Microsoft", "WindowsApps", "winget.exe");
    internal static string[] RuntimeInstallArguments() =>
        ["install", "--id", "Ollama.Ollama", "--exact", "--source", "winget", "--interactive", "--no-upgrade"];

    private void OpenOfficialDownload()
    {
        if (MessageBox.Show(this, "Open the official Ollama Windows download page instead?",
            "Local runtime", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
        try {
            using var process = Process.Start(new ProcessStartInfo("https://ollama.com/download/windows") { UseShellExecute = true });
            state.Text = "Install and start Ollama, then return here and check the local AI.";
        } catch (Exception) {
            state.Text = "Could not open the browser. Visit https://ollama.com/download/windows manually.";
        }
    }
    private async Task InstallRuntimeAsync()
    {
        if (pending is not null || installing || IsDisposed) return;
        if (!File.Exists(WingetPath())) {
            state.Text = "Windows Package Manager is unavailable. The official Ollama installer is an alternative.";
            OpenOfficialDownload();
            return;
        }
        if (MessageBox.Show(this, "Install Ollama using Windows Package Manager? This downloads and runs the " +
            "Ollama installer. Windows may show installation prompts. No API key is needed. " +
            "Existing installations will not be upgraded automatically.",
            "Install local runtime", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
        installing = true;
        check.Enabled = install.Enabled = download.Enabled = test.Enabled = cancel.Enabled = false;
        bool recheck = false;
        try {
            state.Text = "Windows Package Manager is installing Ollama. Complete any prompts in its window.";
            var info = new ProcessStartInfo(WingetPath()) {
                UseShellExecute = false, WorkingDirectory = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData)
            };
            foreach (var argument in RuntimeInstallArguments()) info.ArgumentList.Add(argument);
            using var process = Process.Start(info) ?? throw new InvalidOperationException("Windows did not start App Installer.");
            // Do not forcibly kill an installer or claim that closing this screen
            // rolls back the package manager's changes.
            await process.WaitForExitAsync();
            if (IsDisposed || Disposing) return;
            if (process.ExitCode == 0) {
                state.Text = "Package manager finished. Checking whether Ollama is running...";
                recheck = true;
            } else {
                state.Text = "Installation did not confirm success. Check the local runtime or retry the official installer.";
            }
        } catch (Exception) {
            if (!IsDisposed && !Disposing) state.Text = "Windows Package Manager could not run. Use the official installer if needed.";
        } finally {
            installing = false;
            if (!IsDisposed && !Disposing) check.Enabled = install.Enabled = download.Enabled = test.Enabled = true;
        }
        if (recheck && !IsDisposed && !Disposing) await RunAsync(false);
        else if (!IsDisposed && !Disposing) OpenOfficialDownload();
    }

    // A synthetic prompt verifies real local generation, not merely the presence
    // of model metadata. No player conversation, image or microphone is used.
    private async Task TestResponseAsync()
    {
        if (pending is not null || installing || IsDisposed) return;
        using var operation = new CancellationTokenSource();
        pending = operation;
        check.Enabled = install.Enabled = download.Enabled = test.Enabled = false;
        cancel.Enabled = true;
        try {
            state.Text = "Testing a short synthetic local AI response...";
            if (!await HasModelAsync(operation.Token)) {
                state.Text = "Gemma is missing. Download the model first.";
                return;
            }
            using var deadline = CancellationTokenSource.CreateLinkedTokenSource(operation.Token);
            deadline.CancelAfter(TimeSpan.FromSeconds(90));
            using var body = new StringContent(
                "{\"model\":\"gemma3:4b\",\"stream\":false,\"keep_alive\":\"0s\",\"options\":{\"num_predict\":24,\"num_ctx\":4096},\"messages\":[{\"role\":\"user\",\"content\":\"Say hello to a fictional traveler in one short sentence.\"}]}",
                Encoding.UTF8, "application/json");
            using var response = await Local.PostAsync("api/chat", body, deadline.Token);
            response.EnsureSuccessStatusCode();
            if (!ValidTestReply(await response.Content.ReadAsStringAsync(deadline.Token)))
                throw new InvalidDataException("No completed local answer.");
            if (!IsDisposed) state.Text = "LOCAL AI RESPONSE VERIFIED. No API key needed. Microphone and in-game performance still need separate checks.";
        } catch (OperationCanceledException) {
            if (!IsDisposed) state.Text = operation.IsCancellationRequested
                ? "Test canceled. Local inference may finish on its own."
                : "Local AI response timed out. The model may be loading or the PC may be too slow.";
        } catch (Exception) {
            if (!IsDisposed) state.Text = "Local AI could not produce a valid response. Check Ollama and available memory.";
        } finally {
            pending = null;
            if (!IsDisposed) {
                check.Enabled = install.Enabled = download.Enabled = test.Enabled = true;
                cancel.Enabled = false;
            }
        }
    }

    internal static bool ValidTestReply(string json)
    {
        try {
            using var document = JsonDocument.Parse(json);
            var root = document.RootElement;
            return root.ValueKind == JsonValueKind.Object &&
                root.TryGetProperty("done", out var done) && done.ValueKind == JsonValueKind.True &&
                root.TryGetProperty("message", out var message) && message.ValueKind == JsonValueKind.Object &&
                message.TryGetProperty("role", out var role) && role.ValueKind == JsonValueKind.String && role.GetString() == "assistant" &&
                message.TryGetProperty("content", out var content) && content.ValueKind == JsonValueKind.String &&
                !string.IsNullOrWhiteSpace(content.GetString());
        } catch (JsonException) { return false; }
    }
    private static async Task<bool> HasModelAsync(CancellationToken token)
    {
        using var deadline = CancellationTokenSource.CreateLinkedTokenSource(token);
        deadline.CancelAfter(TimeSpan.FromSeconds(5));
        using var response = await Local.GetAsync("api/tags", deadline.Token);
        response.EnsureSuccessStatusCode();
        return ModelListed(await response.Content.ReadAsStringAsync(deadline.Token));
    }
    internal static bool ModelListed(string listing)
    {
        using var json = JsonDocument.Parse(listing);
        if (json.RootElement.ValueKind != JsonValueKind.Object || !json.RootElement.TryGetProperty("models", out var models) || models.ValueKind != JsonValueKind.Array)
            throw new InvalidDataException("Unexpected model listing.");
        foreach (var item in models.EnumerateArray())
            if (item.ValueKind == JsonValueKind.Object &&
                item.TryGetProperty("name", out var name) && name.ValueKind == JsonValueKind.String &&
                string.Equals(name.GetString(), Model, StringComparison.Ordinal)) return true;
        return false;
    }
    internal static bool SelfTest()
    {
        try {
            if (!ModelListed("{\"models\":[{\"name\":\"gemma3:4b\"}]}") ||
                ModelListed("{\"models\":[]}") ||
                ModelListed("{\"models\":[{\"name\":\"gemma3:4b-cloud\"},{\"name\":\"gemma3:1b\"}]}") ||
                ModelListed("{\"models\":[null,{}, {\"name\":4}]}")) return false;
            foreach (var bad in new[] { "{}", "[]", "{", "{\"models\":null}" }) {
                try { ModelListed(bad); return false; }
                catch (JsonException) { }
                catch (InvalidDataException) { }
            }
            if (!RuntimeInstallArguments().SequenceEqual(new[] {
                "install", "--id", "Ollama.Ollama", "--exact", "--source", "winget", "--interactive", "--no-upgrade" })) return false;
            if (!ValidTestReply("{\"done\":true,\"message\":{\"role\":\"assistant\",\"content\":\"Hello\"}}") ||
                ValidTestReply("{\"done\":false,\"message\":{\"role\":\"assistant\",\"content\":\"Partial\"}}") ||
                ValidTestReply("{\"done\":true,\"message\":{\"role\":\"user\",\"content\":\"Hello\"}}") ||
                ValidTestReply("{\"done\":true,\"message\":{\"role\":\"assistant\",\"content\":\" \"}}") ||
                ValidTestReply("[]") || ValidTestReply("{")) return false;
            return true;
        } catch (Exception) { return false; }
    }
    private async Task RunAsync(bool pull)
    {
        if (pending is not null || installing || IsDisposed) return;
        using var operation = new CancellationTokenSource();
        pending = operation;
        check.Enabled = install.Enabled = download.Enabled = test.Enabled = false;
        cancel.Enabled = true;
        try {
            state.Text = "Checking the local runtime...";
            bool ready = await HasModelAsync(operation.Token);
            if (pull && !ready) {
                state.Text = "Downloading Gemma locally. This can take a while; Moonfall does not send conversations to the cloud.";
                using var deadline = CancellationTokenSource.CreateLinkedTokenSource(operation.Token);
                deadline.CancelAfter(TimeSpan.FromMinutes(45));
                using var body = new StringContent("{\"model\":\"gemma3:4b\",\"stream\":false}", Encoding.UTF8, "application/json");
                using var response = await Local.PostAsync("api/pull", body, deadline.Token);
                response.EnsureSuccessStatusCode();
                using var json = JsonDocument.Parse(await response.Content.ReadAsStringAsync(deadline.Token));
                if (!json.RootElement.TryGetProperty("status", out var result) ||
                    result.ValueKind != JsonValueKind.String || result.GetString() != "success")
                    throw new InvalidDataException("Model download was not confirmed.");
                ready = await HasModelAsync(operation.Token);
            }
            if (!IsDisposed) state.Text = ready
                ? "LOCAL MODEL FOUND. No API key needed. Open Moonfall and use F4/CHAT or F12. First response may take longer."
                : "Ollama is running, but Gemma is missing. Select DOWNLOAD GEMMA MODEL.";
        } catch (OperationCanceledException) {
            if (!IsDisposed) state.Text = operation.IsCancellationRequested
                ? "Check/download wait canceled. Ollama may continue its download. Check again when ready."
                : "Local operation timed out. Start Ollama or check the download, then retry.";
        } catch (Exception) {
            if (!IsDisposed) state.Text = pull
                ? "Local model setup could not finish. Check Ollama, disk space and internet, then retry."
                : "Local runtime unavailable or returned an invalid response. Install or start Ollama and check again.";
        } finally {
            pending = null;
            if (!IsDisposed) {
                check.Enabled = install.Enabled = download.Enabled = test.Enabled = true;
                cancel.Enabled = false;
            }
        }
    }
    protected override void OnFormClosing(FormClosingEventArgs e)
    {
        base.OnFormClosing(e);
        if (!e.Cancel && installing) {
            e.Cancel = true;
            state.Text = "Finish or cancel the Windows installer in its own window before closing this setup.";
        }
        if (!e.Cancel) pending?.Cancel();
    }
}
