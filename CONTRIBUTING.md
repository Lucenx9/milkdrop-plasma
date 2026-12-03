# Contributing

Thank you for your help with Milkdrop Plasma.

- To build, test and install the widget, use the commands in [AGENTS.md](AGENTS.md#commands).
- The rules for the code, the text and the pull requests are in [AGENTS.md](AGENTS.md). They apply to all contributors, human or agent.
- Write all English text in [ASD-STE100 Simplified Technical English](https://www.asd-ste100.org/).
- To report a bug or to ask for a function, use the [issue forms](https://github.com/Lucenx9/milkdrop-plasma/issues/new/choose).

## Publish a release

1. Set `KPlugin.Version` in `package/metadata.json` to the new version.
2. Push a tag with that version and a leading `v`.
3. Open the **Release** workflow in GitHub Actions.
4. Enter the tag in **Run workflow**.
5. Start the workflow.

The workflow builds two x86-64 packages on Debian 13. Keep the file names so existing installations and download links continue to work.
It tests the `.tar.gz` file with the widget updater.
Each release also includes a copy under the archive name that versions 0.1.0 and 0.1.1 use.
It installs the `.plasmoid` file on Debian 13, Fedora 44, Ubuntu 26.04 and current Arch Linux.
Each test loads the audio plugin and update service. It renders a preset with the software Vulkan driver.
It adds both files to a draft before it publishes the release.
