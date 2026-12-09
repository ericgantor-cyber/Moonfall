# Moonfall development notifications

Discord is optional and is not part of NPC inference, microphone capture or game startup. This integration uses an incoming webhook, not a bot account or a Discord Social SDK integration.

## Enable after merging the workflow to main
1. In a private development text channel in Discord, open Edit Channel > Integrations > Webhooks, create a webhook, and copy its URL.
2. In the Moonfall GitHub repository, open Settings > Secrets and variables > Actions > New repository secret. Name it `MOONFALL_DISCORD_WEBHOOK` and paste the URL there. Never post it in an issue, chat, commit or game config.
3. Open Actions > Moonfall Discord development notifications, run the workflow on main with dry_run checked. This checks synthetic formatting and filtering without contacting Discord.
4. To test actual delivery, run on main with dry_run unchecked. Confirm the synthetic message appears in your chosen channel.

## Notification policy
Selected UE5 source, native compile, Windows build and launcher workflow results on main; PRs merged into main; published releases. To also receive failed or timed-out development branch checks, create the Actions repository variable `MOONFALL_DISCORD_BRANCH_FAILURES` with value `true`. Expect more traffic with this option. No notifications for fork runs, canceled jobs or unmerged closed PRs.

Messages contain fixed labels, result enums and GitHub links only. They do not contain build logs, credentials, NPC conversations, microphone audio, screenshots, player data or PR text. No automatic mentions. The workflow does not check out or execute upstream code or consume upstream artifacts; no GitHub token permissions. It is a best-effort notification, never proof that a playable game was produced. No automatic HTTP retry. To disable, remove the Actions secret; revoke the webhook in Discord if compromised.

References: https://support.discord.com/hc/en-us/articles/228383668-Intro-to-Webhooks and https://docs.github.com/en/actions/reference/workflows-and-actions/events-that-trigger-workflows.

## PR backlog digest
Optional daily digest at 16:17 UTC: set Actions repository variable `MOONFALL_DISCORD_DAILY_DIGEST` to `true`. For on-demand delivery, choose `digest` in the workflow's notification input and uncheck dry_run. The digest counts open drafts, non-draft PRs targeting main and other non-drafts, with links to up to five oldest-numbered non-drafts targeting main. These are review candidates, not verified merge-ready PRs. The public GitHub API is read-only and paginated up to 600 PRs; larger sets are explicitly labeled sampled. Counts are a live, non-atomic snapshot. No PR text, usernames, credentials or logs are sent. API failures send no digest. Scheduling is best effort and depends on GitHub Actions and the configured webhook.
