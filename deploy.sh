localectl set-locale LANG=en_US.UTF-8

# https://github.com/jupyterlite/jupyterlite/blob/main/docs/howto/deployment/vercel-netlify.md
#!/bin/bash

yum install wget -y

wget -qO- https://micro.mamba.pm/api/micromamba/linux-64/latest | tar -xvj bin/micromamba

export PATH="$PWD/bin:$PATH"
export MAMBA_ROOT_PREFIX="$PWD/micromamba"
./bin/micromamba config set use_lockfiles False
# Initialize Micromamba shell
./bin/micromamba shell init -s bash # --no-modify-profile -p $MAMBA_ROOT_PREFIX

# Source Micromamba environment directly
eval "$(./bin/micromamba shell hook -s bash)"

# Activate the Micromamba environment
micromamba create -n jupyterenv python=3.11 -c conda-forge -y
micromamba activate jupyterenv

# install the dependencies
# python -m pip install -r requirements.txt

for f in ./built-in-wheels/*.whl; do python -m pip install "$f"; done
# pip install ./built-in-wheels/jupyterlite_core-0.6.0a0-py3-none-any.whl --force-reinstall

# build the JupyterLite site
jupyter lite --version
jupyter lite build --contents content --output-dir dist
# find . -name "*.js.map" -type f -exec rm {} \;
# cp pypi/* dist/pypi/
# cp ./modified/service-worker.js ./dist
