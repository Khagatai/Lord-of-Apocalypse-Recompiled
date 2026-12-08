"""The source gate distinguishes launcher tests from generated guest code."""
import contextlib,importlib.util,io,sys,tempfile,unittest
from pathlib import Path
from unittest.mock import patch

ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('source_audit',ROOT/'tools/audit-source.py')
audit=importlib.util.module_from_spec(spec);spec.loader.exec_module(audit)

class SourceAudit(unittest.TestCase):
    def run_audit(self,name):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);(root/'config').mkdir()
            (root/'config/lordofapocalypse.toml').write_text('[runtime]\ncommit="'+'a'*40+'"\n[previous_runtime]\ncommit="'+'b'*40+'"\n')
            entries=(f'160000 {"a"*40} 0\texternal/nakagawa-recomp\0'
                     f'160000 {"b"*40} 0\texternal/psp-recomp\0'
                     f'100644 {"c"*40} 0\t{name}\0').encode()
            def git(command):
                if command[-3:]==['ls-files','--stage','-z']:return entries
                self.assertEqual(command[-2:],["show",":"+name]);return b'# ordinary source fixture\n'
            with patch.object(audit,'ROOT',root),patch.object(audit.subprocess,'check_output',side_effect=git),contextlib.redirect_stdout(io.StringIO()):
                audit.main()

    def test_launcher_support_test_is_admitted(self):
        self.run_audit('tests/test_recomplauncher.py')

    def test_generated_game_sources_stay_blocked(self):
        for name in ('game_recomp.c','game_recomp_001.c','game_recomp.h','game_recomp_002.cpp'):
            with self.subTest(name=name),self.assertRaisesRegex(ValueError,'Generated game source staged'):
                self.run_audit(name)

if __name__=='__main__':unittest.main()
