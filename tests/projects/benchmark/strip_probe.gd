extends RefCounted
## The probe of a stripped export. A stripped pack must hold this script with its function bodies cut out, in every
## script export mode: text, binary tokens and compressed binary tokens. The marker is spelled only in the body of
## marker(), so the pack's copy of this script holds it exactly when the pack is not stripped.

const SCRIPT_PATH := "res://strip_probe.gd"
const FINGERPRINT_PATH := "res://.godot/grit/fingerprint"
const STRIPPED_FLAG := "stripped"


static func marker() -> String:
	return "grit strip probe: this body ships only in a pack that is not stripped"


## Whether the pack's copy of this script holds the marker exactly when the fingerprint grit adds to the pack does not
## say "stripped". In the editor the scripts are the project's own files, so there is nothing to check.
static func matches_pack() -> bool:
	if OS.has_feature("editor"):
		return true
	var stripped := FileAccess.get_file_as_string(FINGERPRINT_PATH).strip_edges().split("\n").has(STRIPPED_FLAG)
	return contains(pack_copy(), marker().to_utf8_buffer()) != stripped


## This script as the pack holds it: the text in the text mode, otherwise the token buffer of its .gdc, which starts
## with "GDSC", the tokenizer version and the buffer's size before compression (0 if it is not compressed).
static func pack_copy() -> PackedByteArray:
	if FileAccess.file_exists(SCRIPT_PATH):
		return FileAccess.get_file_as_bytes(SCRIPT_PATH)
	var tokens := FileAccess.get_file_as_bytes(SCRIPT_PATH.get_basename() + ".gdc")
	if tokens.size() < 12:
		return PackedByteArray()
	var size := tokens.decode_u32(8)
	var buffer := tokens.slice(12)
	return buffer if size == 0 else buffer.decompress(size, FileAccess.COMPRESSION_ZSTD)


static func contains(bytes: PackedByteArray, part: PackedByteArray) -> bool:
	var text := bytes.hex_encode()
	var needle := part.hex_encode()
	var at := text.find(needle)
	while at % 2 == 1:
		at = text.find(needle, at + 1)
	return at != -1
