extends RefCounted
## A draft the export presets leave out of the pack by their resource selection: export_filter="exclude" lists this
## file. It does not compile, as a work-in-progress script may not. The pack does not hold it, so grit must not
## compile it either: it gets no native code, and its error must not fail the native export.

func draft() -> int:
	var unfinished: int = "not a number yet"
	return unfinished
