from __future__ import annotations

import os


class ReplSkin:
    def __init__(self, software: str, version: str = "1.0.0") -> None:
        self.software = software
        self.version = version
        self.skill_path = os.path.abspath(
            os.path.join(os.path.dirname(__file__), "..", "skills", "SKILL.md")
        )

    def print_banner(self) -> None:
        print(f"{self.software} cli-anything harness v{self.version}")
        print(f"Skill: {self.skill_path}")
        print("Type help for commands, quit to exit.")
        print()

    def prompt(self, context: str = "") -> str:
        if context:
            return f"{self.software}[{context}]> "
        return f"{self.software}> "

    def error(self, message: str) -> None:
        print(f"Error: {message}")

    def help(self, commands: dict[str, str]) -> None:
        print("Commands:")
        for name, description in commands.items():
            print(f"  {name:<22} {description}")

    def print_goodbye(self) -> None:
        print("Bye.")
