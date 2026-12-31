# Contributing

Start with a focused branch. Describe the problem, the affected platform and how another tester can reproduce the result. Keep original attribution with any reused source.

Run these commands from a Git checkout before opening a pull request.

```sh
bash scripts/test-source.sh
git diff --cached --stat
python3 scripts/check-public.py
```

The last command checks tracked paths, including staged additions. Inspect the diff yourself for private data and generated code. Never commit original game files, translated game output, credentials or personal logs. Use synthetic test inputs. Keep hardware tests local and share only relevant, redacted log lines.

## Source releases

Update VERSION, the build scripts, title ID references and CHANGELOG.md together. Test a fresh checkout and compare the local build with the previous version on the same console. Document any untested behavior. Tag the reviewed commit with the version in VERSION. Distribute only the reviewed source tree. Keep game-derived packages and data private.
