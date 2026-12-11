param(
    [Parameter(Mandatory = $true)]
    [string]$CI_JOB_ID,

    [Parameter(Mandatory = $true)]
    [string]$CI_PROJECT_DIR,

    [ValidateSet("ON", "OFF")]
    [string]$BUILD_SHARED_LIBS = "OFF"
)

$ErrorActionPreference = "Stop"

function Invoke-NativeCommand {
    param(
        [Parameter(Mandatory = $true)]
        [scriptblock]$Command
    )

    & $Command

    if ($LASTEXITCODE -ne 0) {
        throw "Command failed with exit code $LASTEXITCODE"
    }
}

function Enable-Msvc2022 {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"

    $vsPath = & $vswhere `
        -latest `
        -products * `
        -version "[17.0,18.0)" `
        -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
        -property installationPath

    if (-not $vsPath) {
        throw "Visual Studio 2022 with C++ tools not found."
    }

    $vcvars = Join-Path $vsPath "VC\Auxiliary\Build\vcvars64.bat"

    $environment = cmd.exe /s /c "`"$vcvars`" >nul && set"

    # `set` prints one variable per line, but the multi-line GitLab variables (CI_COMMIT_MESSAGE,
    # CI_COMMIT_TAG_MESSAGE...) span several lines: their continuation lines may contain a "=" and are
    # not variables. Only valid names are kept, the multi-line variables (vcvars sets none) are left
    # as they are, and SetEnvironmentVariable does not read wildcards in the name, unlike Set-Item.
    foreach ($line in $environment) {
        if ($line -match "^([A-Za-z_][A-Za-z0-9_()]*)=(.*)$") {
            $name = $matches[1]
            $current = [Environment]::GetEnvironmentVariable($name, "Process")
            if ($current -and $current.Contains("`n")) { continue }
            [Environment]::SetEnvironmentVariable($name, $matches[2], "Process")
        }
    }

    $cl = Get-Command cl.exe -ErrorAction Stop
    Write-Host "MSVC compiler found:"
    Write-Host "  $($cl.Source)"
}

# ---------------------------------------------------------------------------
# Configuration
# ---------------------------------------------------------------------------

# Unique environment for this CI job.
# Do NOT reuse the regular py311 environment: we want the current
# conda-forge packages to be resolved at every execution.
$CONDA_PREFIX_CI = Join-Path $env:TEMP "pyagrum-conda-forge-$CI_JOB_ID"

# conda keeps the repodata in the cache of its first writable package directory. The jobs running at
# the same time on this runner must not share it: on Windows, updating it concurrently fails
# (WinError 183, 32 or 2). The shared directory still provides the packages it already holds.
$CONDA_PKGS_CI = Join-Path $env:TEMP "pyagrum-conda-forge-pkgs-$CI_JOB_ID"
$env:CONDA_PKGS_DIRS = "$CONDA_PKGS_CI,$(Join-Path (conda info --base) 'pkgs')"

$BUILD_DIR = Join-Path $CI_PROJECT_DIR "build-conda-forge-preflight"


Write-Host "============================================================"
Write-Host " pyAgrum / conda-forge Windows compatibility test"
Write-Host "============================================================"
Write-Host "Project:      $CI_PROJECT_DIR"
Write-Host "Conda prefix: $CONDA_PREFIX_CI"
Write-Host "Build dir:    $BUILD_DIR"
Write-Host "Shared libs:  $BUILD_SHARED_LIBS"


# ---------------------------------------------------------------------------
# Cleanup from a previous interrupted job
# ---------------------------------------------------------------------------

if (Test-Path $CONDA_PREFIX_CI) {
    Write-Host "Removing previous conda environment..."
    Remove-Item -Recurse -Force $CONDA_PREFIX_CI
}

if (Test-Path $BUILD_DIR) {
    Write-Host "Removing previous build directory..."
    Remove-Item -Recurse -Force $BUILD_DIR
}


try {

    # -----------------------------------------------------------------------
    # Create fresh conda-forge environment
    # -----------------------------------------------------------------------

    Write-Host ""
    Write-Host "Creating fresh conda-forge environment..."

    # No swig: pyAgrum is built from the wrappers committed in
    # wrappers/pyagrum/generated-files
    Invoke-NativeCommand {
        conda create `
            --yes `
            --prefix $CONDA_PREFIX_CI `
            --override-channels `
            --channel conda-forge `
            "python=3.11" `
            "numpy=2" `
            "python-abi3=3.11.*" `
            cmake `
            ninja `
            vs2022_win-64 `
            "pydot>=2" `
            six `
            matplotlib-base `
            ipython `
            ipykernel `
            pandas `
            matplotlib-inline `
            "scikit-learn>=1.7" `
            scipy
    }


    # -----------------------------------------------------------------------
    # Activate environment
    #
    # This also executes the conda-forge MSVC activation scripts installed
    # by vs2022_win-64.
    # -----------------------------------------------------------------------

    Write-Host ""
    Write-Host "Activating conda-forge environment..."

    conda activate $CONDA_PREFIX_CI
    Enable-Msvc2022

    $env:PYTHONUTF8 = "1"
    $env:PYTHONIOENCODING = "utf-8"

    Write-Host ""
    Write-Host "Conda prefix:"
    Write-Host "  $env:CONDA_PREFIX"

    Write-Host ""
    Write-Host "Python:"
    python --version

    Write-Host ""
    Write-Host "CMake:"
    cmake --version

    Write-Host ""
    Write-Host "Ninja:"
    ninja --version

    Write-Host ""
    Write-Host "MSVC:"
    $cl = Get-Command cl.exe -ErrorAction Stop
    Write-Host "  $($cl.Source)"

    # -----------------------------------------------------------------------
    # Paths matching the Windows conda layout
    # -----------------------------------------------------------------------

    $LIBRARY_PREFIX = Join-Path $env:CONDA_PREFIX "Library"
    $SITE_PACKAGES   = Join-Path $env:CONDA_PREFIX "Lib\site-packages"

    # CMake likes forward slashes.
    $LIBRARY_PREFIX_CMAKE = $LIBRARY_PREFIX.Replace("\", "/")
    $CONDA_PREFIX_CMAKE   = $env:CONDA_PREFIX.Replace("\", "/")
    $SITE_PACKAGES_CMAKE  = $SITE_PACKAGES.Replace("\", "/")


    # -----------------------------------------------------------------------
    # Configure
    #
    # Keep this intentionally close to conda-forge's recipe/build.bat: every
    # -D flag below, matches it flag-for-flag, in the same order
    # (conda-forge/pyagrum-feedstock,recipe/build.bat).
    # -----------------------------------------------------------------------

    Write-Host ""
    Write-Host "Configuring pyAgrum..."

    Set-Location $CI_PROJECT_DIR

    Invoke-NativeCommand {
        cmake `
            -LAH `
            -G Ninja `
            -DCMAKE_BUILD_TYPE=Release `
            "-DCMAKE_PREFIX_PATH=$LIBRARY_PREFIX_CMAKE" `
            "-DCMAKE_INSTALL_PREFIX=$LIBRARY_PREFIX_CMAKE" `
            -DCMAKE_UNITY_BUILD=ON `
            -DBUILD_PYTHON=ON `
            "-DBUILD_SHARED_LIBS=$BUILD_SHARED_LIBS" `
            -DPython_FIND_STRATEGY=LOCATION `
            "-DPython_ROOT_DIR=$CONDA_PREFIX_CMAKE" `
            "-DINSTALL_PYTHONDIR=$SITE_PACKAGES_CMAKE" `
            -DAGRUM_PYTHON_SABI=ON `
            "-DCMAKE_CXX_FLAGS=/utf-8 /EHsc" `
            -B $BUILD_DIR `
            .
    }


    # -----------------------------------------------------------------------
    # Build + install
    # -----------------------------------------------------------------------

    Write-Host ""
    Write-Host "Building pyAgrum..."

    $CPU_COUNT = [Environment]::ProcessorCount

    Invoke-NativeCommand {
        cmake `
            --build $BUILD_DIR `
            --target install `
            --config Release `
            --parallel $CPU_COUNT
    }


    # -----------------------------------------------------------------------
    # Tests
    # -----------------------------------------------------------------------

    # A C++ client of the installed shared libraries (issue #212): it gets its
    # compile definitions only from the exported targets.
    if ($BUILD_SHARED_LIBS -eq "ON") {
        Write-Host ""
        Write-Host "Testing a C++ client of the installed libraries..."

        $CLIENT_BUILD_DIR = Join-Path $BUILD_DIR "installed-client"

        Invoke-NativeCommand {
            cmake `
                -G Ninja `
                -DCMAKE_BUILD_TYPE=Release `
                "-DCMAKE_PREFIX_PATH=$LIBRARY_PREFIX_CMAKE" `
                "-DCMAKE_CXX_FLAGS=/utf-8 /EHsc" `
                -S "$CI_PROJECT_DIR\src\testunits\installedClient" `
                -B $CLIENT_BUILD_DIR
        }

        Invoke-NativeCommand { cmake --build $CLIENT_BUILD_DIR }

        Invoke-NativeCommand { & (Join-Path $CLIENT_BUILD_DIR "installedClient.exe") }
    }

    Write-Host ""
    Write-Host "Testing import..."

    Invoke-NativeCommand {
        python -c "import pyagrum; print('pyagrum import OK:', pyagrum.__version__)"
    }


    Write-Host ""
    Write-Host "Running pyAgrum test suite..."

    Invoke-NativeCommand {
        python "$CI_PROJECT_DIR\wrappers\pyagrum\testunits\gumTest.py"
    }


    Write-Host ""
    Write-Host "============================================================"
    Write-Host " CONDA-FORGE WINDOWS PREFLIGHT SUCCESSFUL"
    Write-Host "============================================================"
}
catch {
    Write-Host ""
    Write-Host "============================================================"
    Write-Host " CONDA-FORGE WINDOWS PREFLIGHT FAILED"
    Write-Host "============================================================"

    Write-Host "ERROR: $($_.Exception.Message)"
    Write-Host ""
    Write-Host "STACK:"
    Write-Host $_.ScriptStackTrace

    exit 1
}
finally {

    Set-Location $CI_PROJECT_DIR

    Write-Host ""
    Write-Host "Cleaning temporary build..."

    if (Test-Path $BUILD_DIR) {
        Remove-Item -Recurse -Force $BUILD_DIR -ErrorAction SilentlyContinue
    }

    Write-Host "Removing temporary conda environment..."

    # Leaving an active environment while deleting it is not ideal.
    conda deactivate 2>$null

    if (Test-Path $CONDA_PREFIX_CI) {
        conda env remove --yes --prefix $CONDA_PREFIX_CI 2>$null

        if (Test-Path $CONDA_PREFIX_CI) {
            Remove-Item -Recurse -Force $CONDA_PREFIX_CI `
                -ErrorAction SilentlyContinue
        }
    }

    if (Test-Path $CONDA_PKGS_CI) {
        Remove-Item -Recurse -Force $CONDA_PKGS_CI -ErrorAction SilentlyContinue
    }
}