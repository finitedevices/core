#!/bin/bash

pushd .
    source openembedded-core/oe-init-build-env build

    bitbake finitecore-image
popd