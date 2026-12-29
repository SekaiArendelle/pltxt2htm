"""Launch all built libFuzzer targets in detached background processes."""

import argparse
import os
from pathlib import Path
import signal
import subprocess
import sys
import tempfile


TARGETS = (
    "common_parser",
    "fixedadv_parser",
    "plrichtext_parser",
    "fixedadv_roundtrip",
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, required=True)
    parser.add_argument("fuzzer_args", nargs=argparse.REMAINDER)
    args = parser.parse_args()
    fuzzer_args = args.fuzzer_args
    if fuzzer_args[:1] == ["--"]:
        fuzzer_args = fuzzer_args[1:]

    fuzzing_dir = Path(__file__).resolve().parent.parent / "fuzzing"
    build_dir = args.build_dir.resolve()
    suffix = ".exe" if os.name == "nt" else ""
    executables = [build_dir / (target + suffix) for target in TARGETS]
    for executable in executables:
        if not executable.is_file():
            parser.error(f"fuzzer executable not found: {executable}")

    # Each invocation and target gets its own scratch directory, so libFuzzer
    # -jobs/-workers logs cannot overwrite another target's or session's logs.
    logs_dir = fuzzing_dir / "logs"
    logs_dir.mkdir(parents=True, exist_ok=True)
    run_dir = Path(tempfile.mkdtemp(prefix="all-", dir=logs_dir))
    artifacts_dir = fuzzing_dir / "artifacts"
    artifacts_dir.mkdir(exist_ok=True)
    if os.name == "nt":
        detach = {
            "creationflags": subprocess.DETACHED_PROCESS | subprocess.CREATE_NEW_PROCESS_GROUP,
        }
    else:
        detach = {"start_new_session": True}

    processes = []
    try:
        for target, executable in zip(TARGETS, executables):
            work_dir = run_dir / target
            work_dir.mkdir()
            corpus_dir = fuzzing_dir / "corpus" / target
            corpus_dir.mkdir(parents=True, exist_ok=True)
            log_path = run_dir / f"{target}.log"
            command = [
                str(executable),
                str(corpus_dir),
                str(fuzzing_dir / "seeds" / target),
                f"-dict={fuzzing_dir / 'dictionaries' / 'pltxt.dict'}",
                f"-artifact_prefix={artifacts_dir / (target + '-')}",
                *fuzzer_args,
            ]
            with log_path.open("wb") as log:
                process = subprocess.Popen(
                    command,
                    cwd=work_dir,
                    stdin=subprocess.DEVNULL,
                    stdout=log,
                    stderr=subprocess.STDOUT,
                    **detach,
                )
            processes.append(process)
            print(f"{target}: PID {process.pid}, log {log_path}", flush=True)
    except OSError as error:
        for process in processes:
            if os.name == "nt":
                subprocess.run(
                    ["taskkill", "/PID", str(process.pid), "/T", "/F"],
                    stdout=subprocess.DEVNULL,
                    stderr=subprocess.DEVNULL,
                )
            else:
                try:
                    os.killpg(process.pid, signal.SIGKILL)
                except ProcessLookupError:
                    pass
            process.wait()
        print(f"Failed to launch fuzzers: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
