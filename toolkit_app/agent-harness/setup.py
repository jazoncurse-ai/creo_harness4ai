from setuptools import find_namespace_packages, setup


setup(
    name="cli-anything-creo",
    version="1.0.0",
    description="CLI harness for learning and operating Creo official Pro/TOOLKIT workflows",
    long_description=open("cli_anything/creo/README.md", encoding="utf-8").read(),
    long_description_content_type="text/markdown",
    author="CLI-Anything Contributors",
    license="Apache-2.0",
    packages=find_namespace_packages(include=["cli_anything.*"]),
    python_requires=">=3.10",
    install_requires=["click>=8.0.0"],
    entry_points={
        "console_scripts": [
            "cli-anything-creo=cli_anything.creo.creo_cli:main",
        ],
    },
    package_data={
        "cli_anything.creo": ["skills/*.md"],
    },
)
