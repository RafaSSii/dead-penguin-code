"""Gera src/lexer_styles.inc: para cada lexer do Lexilla, a classe visual de cada estilo.

Uso: python tools/gen_styles.py   (só é preciso rodar de novo ao atualizar o Lexilla)
"""
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent.parent
IFACE = ROOT / "third_party/lexilla/include/LexicalStyles.iface"
OUT = ROOT / "src/lexer_styles.inc"

# A ordem importa: vale a primeira regra que casar com o nome do estilo.
RULES = [
    (r"UNUSED|^WHITE(SPACE)?$|^BLACK_|^BOLD_|^(RED|GREEN|YELLOW|BLUE|MAGENTA|CYAN|WHITE|DEFAULT)_", None),
    (r"ERROR(?!LIST)|ILLEGAL|INVALID|^BAD|STRINGEOL|STRING_EOL|CHARACTEREOL|_WRONG$|TAGUNKNOWN|ATTRIBUTEUNKNOWN", "Error"),
    (r"COMMENT|^POD|DOCSTRING|DOCBLOCK|DOCLINE|^DOXY|DOC_|^REM$|BLOCKQUOTE", "Comment"),
    (r"HEADER|SECTION|^TITLE", "Heading"),
    (r"PREPROC|PRAGMA|MACRO|DIRECTIVE|INCLUDE|^IFDEF|DECORATOR|ANNOTATION|TYPEANNOT|METADATA|^PREWORD", "Preproc"),
    (r"REGEX|REGSUBST|ESCAPE|ESCSEQ|ENTITY|FORMAT", "Escape"),
    (r"CHARACTER|^CHAR$|CHARLITERAL", "Char"),
    (r"STRING|STR$|TRIPLE|HERE|QUOTE|VERBATIM|LITERAL|BACKTICKS|^CDATA|^TEXT_BLOCK|^VALUE$|ATTRIBVAL|CODEBK|^CODE2?$|MSGSTR|MSGID", "String"),
    (r"NUM(BER)?|^FLOAT|INTEGER|HEXDIGIT|^DATE|^TIME|BINARY|^HEX", "Number"),
    (r"FUNC|^METHOD|BUILTIN|BIFS|CMDLET|COMMAND|^CMD|DEFNAME|PROCEDURE|STDAPI", "Function"),
    (r"CLASS|TYPE|WORD2$|KEYWORD2$|KW_SECONDARY|^STRUCT|MODULE|^ENUM", "Type"),
    (r"WORD[3-9]$|KEYWORD[3-9]$|KW_TERTIARY|CONSTANT|GLOBAL|BOOL|^ATOM|^SYMBOL$|REGISTER|LIFETIME", "Constant"),
    (r"WORD|KW|^STATEMENT|INSTRUCTION|^OPCODE|RESERVED|^SELF|^SUPER|^NIL$|^RETURN|^IMPORT", "Keyword"),
    (r"OPERATOR|DELIMITER|BRACE|PUNCT|^SYMBOLS|BRACKET|ASSIGN", "Operator"),
    (r"TAG|^SCRIPT|^XMLSTART|^XMLEND|SGML", "Tag"),
    (r"ATTRIB|PROPERTY|^KEY$|IDENTIFIER2|^ID$|LABEL|^PARAM|ENTITY|PSEUDO", "Attribute"),
    (r"VAR|SCALAR|^ARRAY|^HASH$|EXPANSION|SUBST|INTERP", "Constant"),
    (r"STRONG", "Strong"),
    (r"^EM[12]$", "Emph"),
    (r"LINK|URI|URL|IRI", "Link"),
    (r"^ADDED|ADDITION|PATCH_ADD", "Added"),
    (r"^DELETED|DELETION|PATCH_DELETE", "Deleted"),
    (r"^CHANGED|DIFF_CHANGED", "Changed"),
    (r"ULIST|OLIST|HRULE|POSITION", "Operator"),
    (r"^COMMENT", "Comment"),
]

# Exceções em que o nome engana.
OVERRIDES = {
    "SCE_H_VALUE": "String",
    "SCE_CSS_VALUE": "Constant",
    "SCE_CSS_IDENTIFIER": "Keyword",   # propriedade conhecida
    "SCE_CSS_IDENTIFIER2": "Keyword",
    "SCE_CSS_IDENTIFIER3": "Keyword",
    "SCE_CSS_ID": "Attribute",
    "SCE_CSS_CLASS": "Attribute",
    "SCE_CSS_TAG": "Tag",
    "SCE_CSS_DIRECTIVE": "Preproc",
    "SCE_JSON_PROPERTYNAME": "Attribute",
    "SCE_JSON_KEYWORD": "Constant",
    "SCE_YAML_IDENTIFIER": "Attribute",
    "SCE_YAML_DOCUMENT": "Preproc",
    "SCE_PROPS_KEY": "Attribute",
    "SCE_PROPS_DEFVAL": "String",
    "SCE_TOML_KEY": "Attribute",
    "SCE_TOML_TABLE": "Heading",
    "SCE_DIFF_HEADER": "Heading",
    "SCE_DIFF_COMMAND": "Keyword",
    "SCE_DIFF_POSITION": "Preproc",
    "SCE_P_CLASSNAME": "Type",
    "SCE_P_DEFNAME": "Function",
    "SCE_SH_PARAM": "Constant",
    "SCE_SH_SCALAR": "Constant",
    "SCE_RB_SYMBOL": "Constant",
    "SCE_BAT_COMMAND": "Function",
    "SCE_BAT_WORD": "Keyword",
    "SCE_MAKE_TARGET": "Function",
    "SCE_L_COMMAND": "Keyword",
    "SCE_L_TAG": "Tag",
    "SCE_POWERSHELL_CMDLET": "Function",
    "SCE_POWERSHELL_ALIAS": "Function",
    "SCE_CMAKE_COMMANDS": "Function",
    "SCE_ASM_REGISTER": "Constant",
    "SCE_H_ENTITY": "Escape",
    "SCE_HPHP_HSTRING_VARIABLE": "Constant",
    "SCE_HPHP_COMPLEX_VARIABLE": "Constant",
    "SCE_SQL_WORD2": "Type",
    "SCE_MARKDOWN_PRECHAR": "Operator",
    "SCE_MARKDOWN_BLOCKQUOTE": "Comment",
}


# Só nestas famílias as aspas simples delimitam um caractere; nas demais são texto comum.
REAL_CHARS = ("SCE_C_", "SCE_RUST_", "SCE_D_", "SCE_ADA_", "SCE_HA_", "SCE_CAML_", "SCE_FSHARP_",
              "SCE_ZIG_", "SCE_NIM_", "SCE_JULIA_", "SCE_V_", "SCE_ERLANG_", "SCE_ASM_")


def classify(full, short):
    if full in OVERRIDES:
        return OVERRIDES[full]
    for pattern, cls in RULES:
        if re.search(pattern, short):
            if cls == "Char" and not full.startswith(REAL_CHARS):
                return "String"
            return cls
    return None


def main():
    text = IFACE.read_text(encoding="utf-8")
    values = [(m[1], int(m[2], 0)) for m in re.finditer(r"^val (SCE_\w+)=(\w+)", text, re.M)]
    ids = {m[1]: int(m[2]) for m in re.finditer(r"^val (SCLEX_\w+)=(\d+)", text, re.M)}
    rows = []
    for m in re.finditer(r"^lex (\w+)=(SCLEX_\w+)[ \t]+(.+)$", text, re.M):
        prefixes = m[3].split()
        pairs = {}
        for name, value in values:
            for p in prefixes:
                if name.startswith(p):
                    cls = classify(name, name[len(p):])
                    # 32..39 são estilos reservados pelo Scintilla
                    if cls and value < 256 and not 32 <= value <= 39:
                        pairs.setdefault(value, cls)
                    break
        if pairs and m[2] in ids:
            rows.append((ids[m[2]], m[1], sorted(pairs.items())))
    with OUT.open("w", encoding="utf-8", newline="\n") as f:
        f.write("// Gerado por tools/gen_styles.py. Não edite à mão.\n")
        for lexer, name, pairs in sorted(rows):
            body = ", ".join(f"{{{v}, Cls::{c}}}" for v, c in pairs)
            f.write(f"static const StyleMap k{name}[] = {{{body}}};\n")
        f.write("static const LexerMap kLexers[] = {\n")
        for lexer, name, pairs in sorted(rows):
            f.write(f"\t{{{lexer}, k{name}, {len(pairs)}}},\n")
        f.write("};\n")
    print(len(rows), "lexers")


if __name__ == "__main__":
    main()
