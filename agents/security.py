from core.llm import call_llm
from core.utils import clean_json_response
from core.logger import log_message

class SecurityAgent:

    def run(self, bb):

        firmware = bb.read("firmware")

        with open("prompts/security.txt", "r") as f:
            template = f.read()

        prompt = template + f"\n\nFirmware:\n{firmware}"

        result = call_llm(prompt)

        security = clean_json_response(result)

        bb.write("security", security)

        print("[Security]", security)
        log_message("Security", security)