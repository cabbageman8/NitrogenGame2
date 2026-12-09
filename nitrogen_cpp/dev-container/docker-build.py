"""
Nitrogen C++ Docker Build Extension for Newelle.

Sends a build request to the docker container running build_server.py
and returns the full build log as the tool response.

Installation
-------------
1. Copy this script into your Newelle extentions folder
2. Restart Newelle to load it in

Prerequisites
-------------
1. The nitrogen-dev image is built:   ./build_image.sh
2. The container is running:          docker compose up
   (or manually: docker run -p 8080:8080 nitrogen-dev:latest)

Kept dependency-free (stdlib only).
"""

import json
import time
import urllib.request
import urllib.error
from datetime import datetime
from gettext import gettext as _

from .extensions import NewelleExtension
from .tools import create_io_tool

DEFAULT_URL = "http://localhost:8080"
SECOND_URL = "http://localhost:8081"
BUILD_TIMEOUT = 900  # seconds; the container may take a while


class DockerBuildExtension(NewelleExtension):
    id = "docker-build"
    name = "Docker Build"

    def docker_build(self) -> str:
        """Tool: request a full build from the docker container and return the log."""
        url = f"{DEFAULT_URL}/build"
        started = time.time()

        # Quick status check first (fast-fail if the container isn't up)
        try:
            status_req = urllib.request.urlopen(f"{DEFAULT_URL}/status", timeout=5)
            status_body = status_req.read().decode("utf-8", errors="replace")
        except urllib.error.URLError as exc:
            return (
                f"ERROR: cannot reach build server at {DEFAULT_URL}\n"
                f"  {type(exc).__name__}: {exc.reason}\n\n"
                f"Make sure the container is running:\n"
                f"  cd NitrogenGame2/nitrogen_cpp/dev-container\n"
                f"  docker compose up"
            )

        header = (
            "=" * 60 + "\n"
            "Nitrogen C++ Docker Build\n"
            f"Server  : {DEFAULT_URL}\n"
            f"Test Server  : {SECOND_URL}\n"
            f"Time    : {datetime.now().isoformat(timespec='seconds')}\n"
            f"Status  :\n{status_body.rstrip()}\n"
            + "=" * 60 + "\n"
        )

        # Fire the actual build request
        try:
            req = urllib.request.Request(url)
            resp = urllib.request.urlopen(req, timeout=BUILD_TIMEOUT)
            body = resp.read().decode("utf-8", errors="replace")
        except urllib.error.URLError as exc:
            return header + f"\nERROR: build request failed: {exc}\n"
        except TimeoutError:
            return header + f"\nERROR: build request timed out after {BUILD_TIMEOUT}s\n"

        # Run tests again on the second server to double check
        try:
            test_req = urllib.request.urlopen(f"{SECOND_URL}/test", timeout=BUILD_TIMEOUT)
            test_body = test_req.read().decode("utf-8", errors="replace")
        except urllib.error.URLError as exc:
            return (
                f"ERROR: cannot reach test server at {SECOND_URL}\n"
                f"  {type(exc).__name__}: {exc.reason}\n\n"
                f"Make sure the test server is running."
            )
        except TimeoutError:
            return header + f"\nERROR: test request timed out after {BUILD_TIMEOUT}s\n"

        elapsed = time.time() - started

        # Trim very long output so the tool result stays readable
        if len(body) > 30000:
            body = body[:25000] + "\n... [output truncated] ...\n" + body[-5000:]

        # Determine overall result from the server's own marker
        success = "OVERALL RESULT: SUCCESS" in body

        footer = (
            "-" * 60 + "\n"
            f"Finished in {elapsed:.1f}s\n"
            f"Result  : {'SUCCESS' if success else 'FAILURE'}\n"
        )

        return header + body + test_body + "\n" + footer

    def get_tools(self) -> list:
        return [
            create_io_tool(
                "docker_build",
                "Send a build request to the Nitrogen docker container (build_server.py on port 8080) and return the full build+test log.",
                self.docker_build,
                title=_("Docker Build"),
                tools_group=_("Build"),
            ),
        ]
