# MSVC 14.44 rejects libwebm's nested classes reading the private HasTag
# template (error C2248). Make that one helper public before it is compiled.
from pathlib import Path


def post_source(conanfile):
    if conanfile.name != "libwebm":
        return
    header = next(
        Path(conanfile.source_folder).rglob("master_value_parser.h"))
    text = header.read_text(encoding="utf-8")
    start = "  // Helper struct that will be std::true_type"
    end = "  struct HasTag<Tag, Tag, Tags...> : std::true_type {};\n"
    assert text.count(start) == 1 and text.count(end) == 1
    text = text.replace(start, " public:\n" + start)
    text = text.replace(end, end + "\n private:\n")
    header.write_text(text, encoding="utf-8")
    conanfile.output.info("Made MasterValueParser::HasTag public")
