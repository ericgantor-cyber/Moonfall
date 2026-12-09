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
    private readonly ProgressBar modelProgress;
    private readonly ComboBox profile;
    private readonly Button check, install, download, test, vision, benchmark, cancel;
    private bool installing;
    private CancellationTokenSource? pending;
    internal LocalAiSetup()
    {
        Text = "Moonfall | Local NPC AI";
        ClientSize = new Size(680, 640);
        MinimumSize = new Size(600, 640);
        StartPosition = FormStartPosition.CenterParent;
        Font = new Font("Segoe UI", 11);
        var layout = new TableLayoutPanel { Dock = DockStyle.Fill, Padding = new Padding(18),
            ColumnCount = 1, RowCount = 11 };
        layout.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
        layout.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
        layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 24));
        for (int i=0; i<9; i++) layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 45));
        state = new Label { Dock = DockStyle.Fill, AccessibleName = "Local AI readiness",
            Text = "No API key required. Setup downloads several GB once; keep Ollama running locally. " +
            "Disable Ollama cloud features for offline use. Moonfall remains playable without this setup." };
        modelProgress = new ProgressBar { Dock = DockStyle.Fill, Minimum = 0, Maximum = 100,
            Visible = false, AccessibleName = "Current model download layer progress" };
        profile = new ComboBox { Dock = DockStyle.Fill, DropDownStyle = ComboBoxStyle.DropDownList,
            AccessibleName = "Local AI performance mode", TabIndex = 0 };
        profile.Items.AddRange(new object[] {"Balanced (default)", "Light (shorter replies, unload model)", "Rich (larger context, more memory)"});
        profile.SelectedIndex = ReadProfile() switch { "Light" => 1, "Rich" => 2, _ => 0 };
        profile.SelectedIndexChanged += (_, _) => {
            var chosen = profile.SelectedIndex == 1 ? "Light" : profile.SelectedIndex == 2 ? "Rich" : "Balanced";
            try {
                using var key = Microsoft.Win32.Registry.CurrentUser.CreateSubKey(@"Software\Moonfall\LocalAI");
                key.SetValue("PerformanceMode", chosen, Microsoft.Win32.RegistryValueKind.String);
                state.Text = "Saved " + chosen + " AI mode. Applies at next launch from Moonfall Launcher.";
            } catch (Exception) {
                state.Text = "Could not save performance mode. The launcher will use its previously saved setting.";
            }
        };
        check = MakeButton("CHECK LOCAL AI", 1);
        install = MakeButton("INSTALL LOCAL AI RUNTIME", 2);
        download = MakeButton("DOWNLOAD GEMMA MODEL", 3);
        test = MakeButton("TEST LOCAL AI RESPONSE", 4);
        vision = MakeButton("TEST LOCAL AI VISION", 5);
        benchmark = MakeButton("BENCHMARK LOCAL AI", 6);
        cancel = MakeButton("CANCEL OPERATION", 7);
        cancel.Enabled = false;
        var close = MakeButton("CLOSE", 8);
        close.Click += (_, _) => Close();
        check.Click += async (_, _) => await RunAsync(false);
        install.Click += async (_, _) => await InstallRuntimeAsync();
        test.Click += async (_, _) => await TestResponseAsync();
        vision.Click += async (_, _) => await TestVisionAsync();
        benchmark.Click += async (_, _) => await BenchmarkAsync();
        download.Click += async (_, _) => {
            if (MessageBox.Show(this, "Download the local Gemma model? This requires internet and several GB of disk space. " +
                "No API key is needed. Moonfall will test a synthetic local response after setup. Cancel stops Moonfall waiting; Ollama may continue its download.",
                "Local model download", MessageBoxButtons.YesNo, MessageBoxIcon.Question) == DialogResult.Yes)
                await RunAsync(true);
        };
        cancel.Click += (_, _) => pending?.Cancel();
        layout.Controls.Add(state,0,0);
        layout.Controls.Add(modelProgress,0,1);
        layout.Controls.Add(profile,0,2);
        layout.Controls.Add(check,0,3);
        layout.Controls.Add(install,0,4);
        layout.Controls.Add(download,0,5);
        layout.Controls.Add(test,0,6);
        layout.Controls.Add(vision,0,7);
        layout.Controls.Add(benchmark,0,8);
        layout.Controls.Add(cancel,0,9);
        layout.Controls.Add(close,0,10);
        Controls.Add(layout);
        AcceptButton = check;
        Shown += async (_, _) => await RunAsync(false);
    }

    internal static string NormalizeProfile(string? value) => value == "Light" || value == "Rich" ? value : "Balanced";
    internal static string ReadProfile()
    {
        try {
            using var key = Microsoft.Win32.Registry.CurrentUser.OpenSubKey(@"Software\Moonfall\LocalAI");
            return NormalizeProfile(key?.GetValue("PerformanceMode") as string);
        } catch (Exception) { return "Balanced"; }
    }
    internal static string ProfileArgument(string? value) => "-MoonfallLocalAI=" + NormalizeProfile(value);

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
        profile.Enabled = check.Enabled = install.Enabled = download.Enabled = test.Enabled = vision.Enabled = benchmark.Enabled = cancel.Enabled = false;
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
            if (!IsDisposed && !Disposing) profile.Enabled = check.Enabled = install.Enabled = download.Enabled = test.Enabled = vision.Enabled = benchmark.Enabled = true;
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
        profile.Enabled = check.Enabled = install.Enabled = download.Enabled = test.Enabled = vision.Enabled = benchmark.Enabled = false;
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
                profile.Enabled = check.Enabled = install.Enabled = download.Enabled = test.Enabled = vision.Enabled = benchmark.Enabled = true;
                cancel.Enabled = false;
            }
        }
    }

    // The fixture contains only an artificial solid-color image generated in
    // memory. Never read the desktop, camera, game, microphone or user files.
    internal static string BuildVisionProbe(string color, bool final)
    {
        if (color != "red" && color != "blue") throw new ArgumentException("Unexpected probe color.");
        using var bitmap = new Bitmap(192, 192);
        using (var graphics = Graphics.FromImage(bitmap))
            graphics.Clear(color == "red" ? Color.Red : Color.Blue);
        using var bytes = new MemoryStream();
        bitmap.Save(bytes, System.Drawing.Imaging.ImageFormat.Jpeg);
        return JsonSerializer.Serialize(new {
            model = Model, stream = false, keep_alive = final ? "0s" : "30s",
            options = new { num_predict = 12, num_ctx = 4096, temperature = 0 },
            messages = new[] { new {
                role = "user",
                content = "What is the dominant color of this image? Reply with only RED or BLUE.",
                images = new[] { Convert.ToBase64String(bytes.ToArray()) }
            } }
        });
    }

    internal static bool VisionAnswerMatches(string json, string expected)
    {
        if ((expected != "red" && expected != "blue") || !ValidTestReply(json)) return false;
        using var document = JsonDocument.Parse(json);
        var answer = document.RootElement.GetProperty("message").GetProperty("content").GetString() ?? "";
        return string.Equals(answer.Trim().TrimEnd('.').Trim(), expected, StringComparison.OrdinalIgnoreCase);
    }

    private async Task TestVisionAsync()
    {
        if (pending is not null || installing || IsDisposed) return;
        using var operation = new CancellationTokenSource();
        pending = operation;
        profile.Enabled = check.Enabled = install.Enabled = download.Enabled = test.Enabled = vision.Enabled = benchmark.Enabled = false;
        cancel.Enabled = true;
        try {
            state.Text = "Checking the local model before vision testing...";
            if (!await HasModelAsync(operation.Token)) {
                if (!IsDisposed) state.Text = "Gemma is missing. Download the model first.";
                return;
            }
            using var deadline = CancellationTokenSource.CreateLinkedTokenSource(operation.Token);
            deadline.CancelAfter(TimeSpan.FromSeconds(120));
            var colors = Random.Shared.Next(2) == 0 ? new[] { "red", "blue" } : new[] { "blue", "red" };
            var clock = Stopwatch.StartNew();
            int correct = 0;
            for (int i=0; i<colors.Length; i++) {
                deadline.Token.ThrowIfCancellationRequested();
                if (IsDisposed || Disposing) return;
                state.Text = $"Testing synthetic image {i+1} of {colors.Length}. No game or desktop images are used.";
                using var body = new StringContent(BuildVisionProbe(colors[i], i == colors.Length-1), Encoding.UTF8, "application/json");
                using var response = await Local.PostAsync("api/chat", body, deadline.Token);
                response.EnsureSuccessStatusCode();
                var reply = await response.Content.ReadAsStringAsync(deadline.Token);
                if (!ValidTestReply(reply)) throw new InvalidDataException("Incomplete vision response.");
                if (VisionAnswerMatches(reply, colors[i])) correct++;
            }
            if (!IsDisposed) state.Text = correct == colors.Length
                ? $"LOCAL VISION PROBE PASSED: {correct}/2 colors ({clock.Elapsed.TotalSeconds:F1}s). Real game scene accuracy is not verified."
                : $"LOCAL VISION PROBE INCONCLUSIVE: {correct}/2 colors. Text chat may still work. Try again or check the model/runtime.";
        } catch (OperationCanceledException) {
            if (!IsDisposed) state.Text = operation.IsCancellationRequested
                ? "Vision test canceled. Local inference may finish independently."
                : "Vision test timed out. Model loading or limited memory may be responsible.";
        } catch (Exception) {
            if (!IsDisposed) state.Text = "Vision test failed. Check that the local model supports images and has enough memory. Text chat remains available.";
        } finally {
            pending = null;
            if (!IsDisposed) {
                profile.Enabled = check.Enabled = install.Enabled = download.Enabled = test.Enabled = vision.Enabled = benchmark.Enabled = true;
                cancel.Enabled = false;
            }
        }
    }

    // Use only synthetic independent prompts, with the same context limit as
    // gameplay. The first sample may already be warm; neither is a game FPS test.
    internal static string BuildBenchmarkProbe(bool final, string mode = "Balanced") => JsonSerializer.Serialize(new {
        model = Model, stream = false, keep_alive = final || mode == "Light" ? "0s" : mode == "Rich" ? "60s" : "30s",
        options = new { num_predict = mode == "Light" ? 64 : mode == "Rich" ? 192 : 128, num_ctx = mode == "Rich" ? 8192 : 4096, temperature = 0.65 },
        messages = new[] { new { role = "user",
            content = "You are a fictional innkeeper. Describe a quiet evening in your inn in three short sentences." } }
    });
    internal static string BenchmarkAdvice(double first, double repeat)
    {
        if (!double.IsFinite(first) || !double.IsFinite(repeat) || first < 0 || repeat < 0)
            return "Invalid timing sample.";
        if (first >= 50 || repeat >= 50)
            return "Near or above the in-game text receive limit. Try closing other memory-heavy apps; use native dialogue if needed.";
        if (first >= 15 || repeat >= 15)
            return "Responses may feel slow. Test in-game while monitoring FPS and memory.";
        return "Synthetic replies completed below 15 seconds. Test during gameplay to assess FPS and responsiveness.";
    }
    private async Task BenchmarkAsync()
    {
        if (pending is not null || installing || IsDisposed) return;
        using var operation = new CancellationTokenSource();
        pending = operation;
        profile.Enabled = check.Enabled = install.Enabled = download.Enabled = test.Enabled = vision.Enabled = benchmark.Enabled = false;
        cancel.Enabled = true;
        try {
            state.Text = "Checking model before a two-response synthetic benchmark...";
            if (!await HasModelAsync(operation.Token)) {
                if (!IsDisposed) state.Text = "Gemma is missing. Download the model first.";
                return;
            }
            using var deadline = CancellationTokenSource.CreateLinkedTokenSource(operation.Token);
            deadline.CancelAfter(TimeSpan.FromSeconds(150));
            var timings = new double[2];
            string mode = ReadProfile();
            for (int i=0; i<timings.Length; ++i) {
                deadline.Token.ThrowIfCancellationRequested();
                if (IsDisposed || Disposing) return;
                state.Text = $"Benchmark: synthetic reply {i+1}/2. No game data is used.";
                using var body = new StringContent(BuildBenchmarkProbe(i==1, mode), Encoding.UTF8, "application/json");
                var clock = Stopwatch.StartNew();
                using var response = await Local.PostAsync("api/chat", body, deadline.Token);
                response.EnsureSuccessStatusCode();
                if (!ValidTestReply(await response.Content.ReadAsStringAsync(deadline.Token)))
                    throw new InvalidDataException("Incomplete benchmark response.");
                timings[i] = clock.Elapsed.TotalSeconds;
            }
            if (!IsDisposed) state.Text = $"{mode} mode | First response: {timings[0]:F1}s | Repeat: {timings[1]:F1}s. " +
                BenchmarkAdvice(timings[0],timings[1]) + " This is not a gameplay FPS or cold-start guarantee.";
        } catch (OperationCanceledException) {
            if (!IsDisposed) state.Text = operation.IsCancellationRequested
                ? "Benchmark canceled. Local inference may finish independently."
                : "Benchmark timed out. Check available memory and local runtime.";
        } catch (Exception) {
            if (!IsDisposed) state.Text = "Benchmark could not complete. Check Ollama and model setup.";
        } finally {
            pending = null;
            if (!IsDisposed) {
                profile.Enabled = check.Enabled = install.Enabled = download.Enabled = test.Enabled = vision.Enabled = benchmark.Enabled = true;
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
            if (ParsePullUpdate("{\"status\":\"pulling layer\",\"total\":200,\"completed\":50}") != new PullUpdate(PullStage.Layer,25) ||
                ParsePullUpdate("{\"status\":\"success\"}").Stage != PullStage.Success ||
                ParsePullUpdate("{\"error\":\"failed\"}").Stage != PullStage.Error ||
                ParsePullUpdate("{\"status\":\"checking\",\"total\":10,\"completed\":11}").Stage != PullStage.Other ||
                ParsePullUpdate("{\"status\":\"checking\",\"total\":0,\"completed\":0}").Stage != PullStage.Other) return false;
            foreach (var bad in new[] { "{}", "[]", "{", new string('x',16385) }) {
                try { ParsePullUpdate(bad); return false; }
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
            if (!VisionAnswerMatches("{\"done\":true,\"message\":{\"role\":\"assistant\",\"content\":\"RED.\"}}","red") ||
                VisionAnswerMatches("{\"done\":true,\"message\":{\"role\":\"assistant\",\"content\":\"BLUE\"}}","red") ||
                VisionAnswerMatches("{\"done\":true,\"message\":{\"role\":\"assistant\",\"content\":\"RED or BLUE\"}}","red") ||
                VisionAnswerMatches("{\"done\":false,\"message\":{\"role\":\"assistant\",\"content\":\"RED\"}}","red")) return false;
            if (ProfileArgument("Light") != "-MoonfallLocalAI=Light" ||
                ProfileArgument("Rich") != "-MoonfallLocalAI=Rich" ||
                ProfileArgument("Rich -unexpected") != "-MoonfallLocalAI=Balanced" ||
                ProfileArgument(null) != "-MoonfallLocalAI=Balanced") return false;
            foreach (var mode in new[] {"Light","Rich"}) {
                using var probe = JsonDocument.Parse(BuildBenchmarkProbe(false,mode));
                var options = probe.RootElement.GetProperty("options");
                if (options.GetProperty("num_predict").GetInt32() != (mode == "Light" ? 64 : 192) ||
                    options.GetProperty("num_ctx").GetInt32() != (mode == "Light" ? 4096 : 8192)) return false;
            }
            if (!BenchmarkAdvice(50,1).StartsWith("Near") || !BenchmarkAdvice(1,50).StartsWith("Near") ||
                !BenchmarkAdvice(15,1).StartsWith("Responses") || !BenchmarkAdvice(1,14.9).StartsWith("Synthetic") ||
                !BenchmarkAdvice(double.NaN,1).StartsWith("Invalid") || !BenchmarkAdvice(-1,1).StartsWith("Invalid")) return false;
            foreach (bool final in new[] {false,true}) {
                using var probe = JsonDocument.Parse(BuildBenchmarkProbe(final));
                var root = probe.RootElement;
                if (root.GetProperty("model").GetString() != Model ||
                    root.GetProperty("keep_alive").GetString() != (final ? "0s" : "30s") ||
                    root.GetProperty("options").GetProperty("num_ctx").GetInt32() != 4096 ||
                    root.GetProperty("options").GetProperty("num_predict").GetInt32() != 128 ||
                    root.GetProperty("messages").GetArrayLength() != 1) return false;
            }
            foreach (var color in new[] {"red","blue"}) {
                using var probe = JsonDocument.Parse(BuildVisionProbe(color, true));
                var root = probe.RootElement;
                if (root.GetProperty("model").GetString() != Model ||
                    root.GetProperty("keep_alive").GetString() != "0s" ||
                    root.GetProperty("messages").GetArrayLength() != 1) return false;
                var message = root.GetProperty("messages")[0];
                if (message.GetProperty("images").GetArrayLength() != 1 ||
                    message.GetProperty("content").GetString() != "What is the dominant color of this image? Reply with only RED or BLUE.") return false;
                var jpeg = Convert.FromBase64String(message.GetProperty("images")[0].GetString()!);
                if (jpeg.Length > 131072 || jpeg.Length < 4 || jpeg[0] != 255 || jpeg[1] != 216) return false;
                using var source = new MemoryStream(jpeg);
                using var image = new Bitmap(source);
                var pixel = image.GetPixel(96,96);
                if (image.Width != 192 || image.Height != 192 ||
                    (color == "red" ? pixel.R <= pixel.B : pixel.B <= pixel.R)) return false;
            }
            return true;
        } catch (Exception) { return false; }
    }
    internal enum PullStage { Other, Layer, Success, Error }
    internal readonly record struct PullUpdate(PullStage Stage, int Percent);
    internal static PullUpdate ParsePullUpdate(string json)
    {
        if (string.IsNullOrEmpty(json) || json.Length > 16384) throw new InvalidDataException("Invalid progress frame.");
        using var document = JsonDocument.Parse(json);
        var root = document.RootElement;
        if (root.ValueKind != JsonValueKind.Object) throw new InvalidDataException("Invalid progress object.");
        if (root.TryGetProperty("error", out _)) return new(PullStage.Error, 0);
        if (!root.TryGetProperty("status", out var status) || status.ValueKind != JsonValueKind.String)
            throw new InvalidDataException("Missing progress status.");
        if (status.GetString() == "success") return new(PullStage.Success, 100);
        if (root.TryGetProperty("total", out var total) && total.ValueKind == JsonValueKind.Number &&
            total.TryGetInt64(out var size) && size > 0 &&
            root.TryGetProperty("completed", out var completed) && completed.ValueKind == JsonValueKind.Number &&
            completed.TryGetInt64(out var done) && done >= 0 && done <= size)
            return new(PullStage.Layer, (int)Math.Clamp(done * 100.0 / size, 0, 100));
        return new(PullStage.Other, 0);
    }

    // Ollama returns newline-delimited JSON. Bound each frame before decoding
    // and avoid presenting per-layer percentages as whole-model progress.
    private async Task DownloadModelAsync(CancellationToken token)
    {
        using var deadline = CancellationTokenSource.CreateLinkedTokenSource(token);
        deadline.CancelAfter(TimeSpan.FromMinutes(45));
        using var request = new HttpRequestMessage(HttpMethod.Post, "api/pull") {
            Content = new StringContent("{\"model\":\"gemma3:4b\",\"stream\":true}", Encoding.UTF8, "application/json")
        };
        using var response = await Local.SendAsync(request, HttpCompletionOption.ResponseHeadersRead, deadline.Token);
        response.EnsureSuccessStatusCode();
        await using var stream = await response.Content.ReadAsStreamAsync(deadline.Token);
        var buffer = new byte[4096];
        var frame = new byte[16384];
        int used = 0;
        bool success = false;
        long lastUpdate = -1000;
        var clock = Stopwatch.StartNew();
        void ApplyFrame()
        {
            deadline.Token.ThrowIfCancellationRequested();
            if (used == 0) return;
            var json = Encoding.UTF8.GetString(frame, 0, used).Trim();
            used = 0;
            if (json.Length == 0) return;
            if (success) throw new InvalidDataException("Unexpected progress after success.");
            var update = ParsePullUpdate(json);
            if (update.Stage == PullStage.Error) throw new InvalidDataException("Ollama reported a model download error.");
            if (update.Stage == PullStage.Success) { success = true; return; }
            if (IsDisposed || Disposing || clock.ElapsedMilliseconds - lastUpdate < 250) return;
            lastUpdate = clock.ElapsedMilliseconds;
            modelProgress.Visible = true;
            modelProgress.Style = update.Stage == PullStage.Layer ? ProgressBarStyle.Continuous : ProgressBarStyle.Marquee;
            if (update.Stage == PullStage.Layer) modelProgress.Value = update.Percent;
            state.Text = update.Stage == PullStage.Layer
                ? $"Downloading model layer: {update.Percent}% (not total download progress)."
                : "Preparing or verifying local model files...";
        }
        while (true) {
            int count = await stream.ReadAsync(buffer.AsMemory(), deadline.Token);
            if (count == 0) break;
            for (int i = 0; i < count; ++i) {
                if (buffer[i] == 10) ApplyFrame();
                else {
                    if (used == frame.Length) throw new InvalidDataException("Model progress frame too large.");
                    frame[used++] = buffer[i];
                }
            }
        }
        ApplyFrame();
        if (!success) throw new InvalidDataException("Model download ended without success.");
    }

    private async Task RunAsync(bool pull)
    {
        if (pending is not null || installing || IsDisposed) return;
        using var operation = new CancellationTokenSource();
        pending = operation;
        profile.Enabled = check.Enabled = install.Enabled = download.Enabled = test.Enabled = vision.Enabled = benchmark.Enabled = false;
        cancel.Enabled = true;
        bool testAfterDownload = false;
        try {
            state.Text = "Checking the local runtime...";
            bool ready = await HasModelAsync(operation.Token);
            if (pull && !ready) {
                state.Text = "Downloading Gemma locally. This can take a while; Moonfall does not send conversations to the cloud.";
                modelProgress.Visible = true;
                modelProgress.Style = ProgressBarStyle.Marquee;
                await DownloadModelAsync(operation.Token);
                ready = await HasModelAsync(operation.Token);
            }
            testAfterDownload = pull && ready && !operation.IsCancellationRequested;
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
                profile.Enabled = check.Enabled = install.Enabled = download.Enabled = test.Enabled = vision.Enabled = benchmark.Enabled = true;
                cancel.Enabled = false;
                modelProgress.Visible = false;
            }
        }
        if (testAfterDownload && !IsDisposed && !Disposing && !operation.IsCancellationRequested)
            await TestResponseAsync();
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
