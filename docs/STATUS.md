# Status - end of 2022

The foundation is in place: build system, utility layer, four containers and
the two persistent formats (WAL and SSTable) are implemented and tested.

Next milestone: assemble these pieces into a database handle with put/get/delete,
flush and compaction, then expose a command line tool.

Known limitations: there is no database orchestration layer yet, lookups do
not consider multiple tables, and compaction exists only as a design sketch.
