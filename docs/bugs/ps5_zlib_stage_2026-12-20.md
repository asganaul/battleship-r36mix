# PS5 packaging fetched zlib twice

The [manual build](https://github.com/lucasliet/BattleShip-remix/actions/runs/50668450557/job/156346807680)
and the [port.17 job](https://github.com/lucasliet/BattleShip-remix/actions/runs/50670049999/job/156351806061)
restored the same PS5 toolchain cache. Both linked the game and started building
zlib 1.3.2 for the host tools. The second job failed the archive SHA-256 check
before generating `runtime/libc.prx`. The log did not retain the response body
or its digest, so the reason for the different bytes is unknown.

`build-gl-sdk.sh` prepares the boilerplate's native dependencies inside the
toolchain. Each fresh title has its own `.deps/native`. The staging script
copied the SDK but left the zlib source behind. The boilerplate therefore ran
`wget` again, even on a cache hit. The official archive and the cached copy
both matched the pinned digest when checked after the failure.

`native-app-stage.sh` now seeds the title with the cached source archive.
The boilerplate still selects the pinned version, checks SHA-256 before
extraction and builds the host library locally. Its normal download path
remains available if the archive is missing or fails verification.

With the PS5 toolchain prepared, run `bash tests/ps5/test_zlib_stage.sh`.
The test blocks wget, stages the spike in a new directory and verifies the
packaged runtime against the pinned manifest. Before the fix it stopped at
the download in the runtime target. After the fix it passed. An isolated
negative check with a damaged cache and an invalid download failed the
checksum before extraction. A full Remix build staged in a fresh directory
with wget blocked also passed the runtime manifest and ZIP integrity checks.
