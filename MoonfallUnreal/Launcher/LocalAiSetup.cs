using System.Diagnostics;
using System.Drawing;
using System.Net.Http;
using System.Text;
using System.Text.Json;
using System.Windows.Forms;

namespace MoonfallLauncher;

// No automatic installation, downloads, credentials or cloud requests.
internal sealed class LocalAiSetup : Form
{
    private const string Model = "gemma3:4b";
    private static readonly HttpClient Local = new(new HttpClientHandler {
        UseProxy = false, AllowAutoRedirect = false, UseCookies = false, UseDefaultCredentials = false
    }) { BaseAddress = new Uri("http://127.0.0.1:11434/"), Timeout = System.Threading.Timeout.InfiniteTimeSpan,
        MaxResponseContentBufferSize = 1024 * 1024 };
    private readonly Label state;
    private readonly Button check, install, download, cancel;
    private CancellationTokenSource? pending;
    internal LocalAiSetup()
    {
        Text = "Moonfall | Local NPC AI";
        ClientSize = new Size(640, 380);
        MinimumSize = new Size(580, 380);
        StartPosition = FormStartPosition.CenterParent;
        Font = new Font("Segoe UI", 11);
        var layout = new TableLayoutPanel { Dock = DockStyle.Fill, Padding = new Padding(18),
            ColumnCount = 1, RowCount = 6 };
        layout.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
        layout.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
        for (int i=0; i<5; i++) layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 45));
        state = new Label { Dock = DockStyle.Fill, AccessibleName = "Local AI readiness",
            Text = "No API key required. Setup downloads several GB once; keep Ollama running locally. " +
            "Disable Ollama cloud features for offline use. Moonfall remains playable without this setup." };
        check = MakeButton("CHECK LOCAL AI", 0);
        install = MakeButton("INSTALL OLLAMA", 1);
        download = MakeButton("DOWNLOAD GEMMA MODEL", 2);
        cancel = MakeButton("CANCEL CHECK / DOWNLOAD", 3);
        cancel.Enabled = false;
        var close = MakeButton("CLOSE", 4);
        close.Click += (_, _) => Close();
        check.Click += async (_, _) => await RunAsync(false);
        install.Click += (_, _) => InstallRuntime();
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
        layout.Controls.Add(cancel,0,4);
        layout.Controls.Add(close,0,5);
        Controls.Add(layout);
        AcceptButton = check;
        Shown += async (_, _) => await RunAsync(false);
    }

    private static Button MakeButton(string text, int index) => new() {
        Text = text, AccessibleName = text, Dock = DockStyle.Fill, TabIndex = index,
        Margin = new Padding(0,3,0,3)
    };
    private void InstallRuntime()
    {
        if (pending is not null) return;
        if (MessageBox.Show(this, "Open the official Ollama Windows download page? Install and start Ollama, " +
            "then return here and select CHECK LOCAL AI.", "Install local runtime",
            MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
        try {
            using var process = Process.Start(new ProcessStartInfo("https://ollama.com/download/windows") { UseShellExecute = true });
            state.Text = "Install and start Ollama from the official download page, then check again.";
        } catch (Exception) {
            state.Text = "Could not open the browser. Visit https://ollama.com/download/windows manually.";
        }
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
            return true;
        } catch (Exception) { return false; }
    }
    private async Task RunAsync(bool pull)
    {
        if (pending is not null || IsDisposed) return;
        using var operation = new CancellationTokenSource();
        pending = operation;
        check.Enabled = install.Enabled = download.Enabled = false;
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
                check.Enabled = install.Enabled = download.Enabled = true;
                cancel.Enabled = false;
            }
        }
    }
    protected override void OnFormClosing(FormClosingEventArgs e)
    {
        base.OnFormClosing(e);
        if (!e.Cancel) pending?.Cancel();
    }
}
