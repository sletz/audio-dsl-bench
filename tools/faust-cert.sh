#!/bin/bash
# faust of the ocpp* and best* engines with the libraries of the bench. build.sh exports
# FAUST_CERT_BIN and FAUSTLIB (from TOOLCHAIN=... or its defaults); run alone, it uses
# tools/faust-ref (CERT_BIN=faust-cert4 selects another build) and the faustlibraries checkout.
H="$(cd "$(dirname "$0")/.." && pwd)"
exec "${FAUST_CERT_BIN:-$H/tools/${CERT_BIN:-faust-ref}}" "$@" -I "${FAUSTLIB:-/Users/letz/Developpements/faustlibraries}"
