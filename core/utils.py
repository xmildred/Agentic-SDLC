import json


VALID_JSON_ESCAPES = {'"', "\\", "/", "b", "f", "n", "r", "t", "u"}


def escape_invalid_json_backslashes(text):
    fixed = []
    index = 0
    while index < len(text):
        char = text[index]
        if char == "\\":
            next_char = text[index + 1] if index + 1 < len(text) else ""
            if next_char and next_char not in VALID_JSON_ESCAPES:
                fixed.append("\\\\")
            else:
                fixed.append(char)
            index += 1
            continue
        fixed.append(char)
        index += 1
    return "".join(fixed)


def escape_unescaped_quotes_in_strings(text):
    fixed = []
    in_string = False
    escaped = False

    for index, char in enumerate(text):
        if char == "\\" and in_string:
            fixed.append(char)
            escaped = not escaped
            continue

        if char == '"' and not escaped:
            if not in_string:
                in_string = True
                fixed.append(char)
                continue

            next_index = index + 1
            while next_index < len(text) and text[next_index].isspace():
                next_index += 1
            next_char = text[next_index] if next_index < len(text) else ""

            # In valid JSON, a closing quote is followed by a structural
            # delimiter. If it is followed by normal text, it is probably an
            # unescaped quote inside an LLM-generated string value.
            if next_char in {":", ",", "}", "]", ""}:
                in_string = False
                fixed.append(char)
            else:
                fixed.append('\\"')
            continue

        fixed.append(char)
        escaped = False

    return "".join(fixed)


def clean_json_response(response_text):
    cleaned = response_text.strip()

    # LLMs often wrap the whole JSON response in a markdown code fence.
    # Remove only that outer wrapper; do not strip fences that may be part of
    # a JSON string, such as generated source code.
    if cleaned.startswith("```"):
        lines = cleaned.splitlines()
        if lines and lines[0].strip().startswith("```"):
            lines = lines[1:]
        if lines and lines[-1].strip() == "```":
            lines = lines[:-1]
        cleaned = "\n".join(lines).strip()

    try:
        return json.loads(cleaned)
    except json.JSONDecodeError:
        try:
            return json.loads(escape_invalid_json_backslashes(cleaned))
        except json.JSONDecodeError:
            pass
        try:
            repaired = escape_unescaped_quotes_in_strings(escape_invalid_json_backslashes(cleaned))
            return json.loads(repaired)
        except json.JSONDecodeError:
            pass

        # Some model responses include text before/after the JSON object.
        # Decode from the first opening brace and ignore trailing commentary.
        start = cleaned.find("{")
        if start == -1:
            raise
        decoder = json.JSONDecoder()
        candidate = cleaned[start:]
        try:
            parsed, _ = decoder.raw_decode(candidate)
        except json.JSONDecodeError:
            try:
                parsed, _ = decoder.raw_decode(escape_invalid_json_backslashes(candidate))
            except json.JSONDecodeError:
                repaired = escape_unescaped_quotes_in_strings(escape_invalid_json_backslashes(candidate))
                parsed, _ = decoder.raw_decode(repaired)
        return parsed
