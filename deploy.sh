LANG=en_US.UTF-8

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

export matrix_emsdk_ver = ["3.1.45"]

# - name: Setup emsdk
# shell: bash -l {0}
# run: |
cd $HOME
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
./emsdk install  ${{ matrix_emsdk_ver }}
./emsdk activate  ${{ matrix_emsdk_ver }}
################################################################
# C++ build
################################################################
# - name: Build
#   shell: bash -l {0}
#   run: |

# emsdk activate ${{ matrix.emsdk_ver }}
# source $CONDA_EMSDK_DIR/emsdk_env.sh

$HOME/emsdk/emsdk activate ${{matrix_emsdk_ver}}
source $HOME/emsdk/emsdk_env.sh

micromamba create -f environment-wasm-host.yml --platform=emscripten-wasm32

mkdir build
pushd build

export EMPACK_PREFIX=$MAMBA_ROOT_PREFIX/envs/xeus-javascript-wasm-build
export PREFIX=$MAMBA_ROOT_PREFIX/envs/xeus-javascript-wasm-host
export CMAKE_PREFIX_PATH=$PREFIX
export CMAKE_SYSTEM_PREFIX_PATH=$PREFIX

emcmake cmake \
  -DCMAKE_BUILD_TYPE=Release                        \
  -DCMAKE_PREFIX_PATH=$PREFIX                       \
  -DCMAKE_INSTALL_PREFIX=$PREFIX                    \
  -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=ON            \
  ..

make -j${{ steps.cpu-cores.outputs.count }} install

################################################################
# jupyterlite page
################################################################
# - name: Build jupyterlite page
#   shell: bash -l {0}
#   run: |
export PREFIX=$MAMBA_ROOT_PREFIX/envs/xeus-javascript-wasm-host
for f in ./built-in-wheels/*.whl; do pip install "$f"; done      
pip install ./built-in-wheels/jupyterlite_xeus-3.1.4-py3-none-any.whl --force-reinstall
# build jupyterlite
jupyter lite build  \
  --contents=notebooks \
  --XeusAddon.prefix=$PREFIX
      
################################################################
# uglify js files
################################################################
# - name: uglify js files
#   shell: bash -l {0}
#   run: |
find . -name "*.js.map" -type f -exec rm {} \;
npm install uglify-js -g
find . -name "*.js"
find . -name "*.js" -exec uglifyjs {} -o {} \;
# find ./dist/extensions/jupyterlite-prompts -name "*.js" -exec uglifyjs {} -o {} \;

################################################################
# fix permissions
################################################################
# - name: Fix permissions
#   run: |
chmod -c -R +rX "build_wasm/_output/" | while read line; do
  echo "::warning title=Invalid file permissions automatically fixed::$line"
done
# cp pypi/* dist/pypi/
# cp ./modified/service-worker.js ./dist
