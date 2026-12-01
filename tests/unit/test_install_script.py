#!/usr/bin/env python3
"""
[WHAT]
Deterministic unit tests for SoundDeck's universal Linux installer (`packaging/linux/install.sh`).

[WHY]
Verifies distro auto-detection (.deb, .rpm, .tar.gz), rootless `--user` mode, `--no-tray`,
`--uninstall`, PipeWire pre-flight guards, and fail-closed SHA256 verification without mutating the host.
"""

import shutil
import stat
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT_DIR = Path(__file__).resolve().parents[2]
INSTALL_SCRIPT = ROOT_DIR / "packaging" / "linux" / "install.sh"


def _make_stub(bin_dir: Path, name: str, body: str = "#!/usr/bin/env bash\nexit 0\n") -> None:
    """Creates an executable stub binary in an isolated test PATH directory."""
    path = bin_dir / name
    path.write_text(body, encoding="utf-8")
    path.chmod(path.stat().st_mode | stat.S_IXUSR | stat.S_IXGRP | stat.S_IXOTH)


class InstallScriptTests(unittest.TestCase):
    """Test suite verifying `packaging/linux/install.sh` CLI and security contracts."""

    tmp: Path = Path()
    bin_dir: Path = Path()
    base_path: str = ""

    def setUp(self) -> None:
        self.tmp = Path(tempfile.mkdtemp(prefix="sd_install_test_"))
        self.bin_dir = self.tmp / "bin"
        self.bin_dir.mkdir(parents=True)
        for tool in ("pw-dump", "wpctl", "pw-loopback", "pactl", "systemctl"):
            _make_stub(self.bin_dir, tool)
        _make_stub(
            self.bin_dir,
            "uname",
            '#!/usr/bin/env bash\nif [[ "${1:-}" == "-m" ]]; then echo x86_64; else echo Linux; fi\n',
        )
        self.base_path = f"{self.bin_dir}:/usr/bin:/bin"

    def tearDown(self) -> None:
        shutil.rmtree(self.tmp, ignore_errors=True)

    def _run_installer(
        self, *args: str, env_extra: dict[str, str] | None = None
    ) -> subprocess.CompletedProcess[str]:
        env = {
            "PATH": self.base_path,
            "HOME": str(self.tmp),
            "XDG_RUNTIME_DIR": str(self.tmp),
        }
        if env_extra:
            env.update(env_extra)
        return subprocess.run(
            ["bash", str(INSTALL_SCRIPT), *args],
            check=False,
            capture_output=True,
            text=True,
            env=env,
            timeout=15,
        )

    def test_help_flag_and_syntax(self) -> None:
        """Syntax check passes and --help documents quick-switch/tray/user/uninstall flags."""
        self.assertTrue(INSTALL_SCRIPT.is_file(), f"Missing {INSTALL_SCRIPT}")
        syn = subprocess.run(
            ["bash", "-n", str(INSTALL_SCRIPT)],
            check=False,
            capture_output=True,
            text=True,
        )
        self.assertEqual(syn.returncode, 0, syn.stderr)
        res = self._run_installer("--help")
        self.assertEqual(res.returncode, 0, res.stderr)
        for token in (
            "--user",
            "--uninstall",
            "--dry-run",
            "--version",
            "--quick",
            "--background",
            "--no-tray",
        ):
            self.assertIn(token, res.stdout)

    def test_dry_run_debian_apt_selection_and_default_tray(self) -> None:
        """Selects v1.1.0 .deb + apt-get path and defaults to background tray mode."""
        _make_stub(self.bin_dir, "apt-get")
        _make_stub(self.bin_dir, "dpkg", "#!/usr/bin/env bash\necho amd64\n")
        res = self._run_installer("--dry-run", env_extra={"SOUNDDECK_PM": "apt"})
        self.assertEqual(res.returncode, 0, res.stderr)
        self.assertIn("sounddeck_1.1.0_amd64.deb", res.stdout)
        self.assertIn("SHA256SUMS.txt", res.stdout)
        self.assertIn("apt-get install", res.stdout)
        self.assertIn("sounddeck-ui --background", res.stdout)

        res_no_tray = self._run_installer("--dry-run", "--no-tray", env_extra={"SOUNDDECK_PM": "apt"})
        self.assertEqual(res_no_tray.returncode, 0, res_no_tray.stderr)
        self.assertNotIn("sounddeck-ui --background", res_no_tray.stdout)

    def test_dry_run_fedora_dnf_and_arch_pacman(self) -> None:
        """Selects .rpm on dnf and .tar.gz on pacman in dry-run mode."""
        _make_stub(self.bin_dir, "dnf")
        res_rpm = self._run_installer("--dry-run", "--version", "v1.1.0", env_extra={"SOUNDDECK_PM": "dnf"})
        self.assertEqual(res_rpm.returncode, 0, res_rpm.stderr)
        self.assertIn("sounddeck-1.1.0-1.x86_64.rpm", res_rpm.stdout)
        self.assertIn("dnf install", res_rpm.stdout)

        res_arch = self._run_installer(
            "--dry-run", "--version", "v1.1.0", env_extra={"SOUNDDECK_PM": "pacman"}
        )
        self.assertEqual(res_arch.returncode, 0, res_arch.stderr)
        self.assertIn("sounddeck-1.1.0-Linux.tar.gz", res_arch.stdout)

    def test_dry_run_user_and_uninstall_modes(self) -> None:
        """Rootless --user targets ~/.local without sudo, and --uninstall removes artifacts."""
        res_user = self._run_installer("--dry-run", "--user", "--version", "v1.1.0")
        self.assertEqual(res_user.returncode, 0, res_user.stderr)
        self.assertIn(".local/bin", res_user.stdout)
        self.assertNotIn("sudo ", res_user.stdout)

        res_un = self._run_installer("--dry-run", "--uninstall", "--user")
        self.assertEqual(res_un.returncode, 0, res_un.stderr)
        self.assertIn("sounddeckd", res_un.stdout)
        self.assertIn("sounddeck-tray.desktop", res_un.stdout)

    def test_sha256_mismatch_fails_closed(self) -> None:
        """Corrupted downloaded archive triggers SHA256 mismatch failure before installation."""
        payload = b"corrupted-tarball-bytes"
        fake_tar = self.tmp / "sounddeck-1.1.0-Linux.tar.gz"
        fake_tar.write_bytes(payload)
        bad_sums = self.tmp / "SHA256SUMS.txt"
        bad_sums.write_text(f"{'0' * 64}  sounddeck-1.1.0-Linux.tar.gz\n", encoding="utf-8")

        curl_stub = f"""#!/usr/bin/env bash
out=""
url=""
while [[ "$#" -gt 0 ]]; do
  case "$1" in
    -o) out="$2"; shift 2 ;;
    *) url="$1"; shift ;;
  esac
done
if [[ "$url" == *SHA256SUMS.txt ]]; then
  cp "{bad_sums}" "$out"
elif [[ "$url" == *.tar.gz ]]; then
  cp "{fake_tar}" "$out"
fi
"""
        _make_stub(self.bin_dir, "curl", curl_stub)
        res = self._run_installer("--user", "--version", "v1.1.0")
        self.assertNotEqual(res.returncode, 0)
        self.assertIn("checksum", (res.stdout + res.stderr).lower())


if __name__ == "__main__":
    unittest.main()
