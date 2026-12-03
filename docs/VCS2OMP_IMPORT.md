# VCS2OMP world import status

Source: https://github.com/spicybung/VCS2OMP, branch `omp`.
The repository metadata declares GPL-3.0. Its source contains a Pawn/open.mp
filterscript plus DFF model files and TXD texture dictionaries.

## Rights gate

The GPL-3.0 notice applies to the repository's GPL-licensed code; it does not
automatically grant rights to redistribute Rockstar Games' Vice City Stories model
and texture assets. This change does not copy DFF/TXD payloads into Venturas.
Obtain and document the relevant rights before packaging those assets commercially.

## Current implementation status

The legacy Android blockout ground, hard-coded SA prop loads, SA world texture
loading, and old collision boxes are disabled. The character is rendered without
animation palette updates (bind-pose path). Touch-look now writes the smoothed
camera targets, with sensitivity normalized by viewport dimensions.

This is an import foundation, not a completed world port. DFF/TXD decoding,
object placement conversion, material linking, collision extraction, spatial
chunking, and in-game validation remain outstanding.

The placement inventory step is diagnostic and does not block the Android compile/package job.
