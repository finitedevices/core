#!/bin/bash

pushd .
    source poky/oe-init-build-env build

    bitbake finitecore-image
popd