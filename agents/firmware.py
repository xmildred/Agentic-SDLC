from core.llm import call_llm
from core.utils import clean_json_response
from core.logger import log_message

class FirmwareAgent:

    def run(self, bb):

        hardware = bb.read("hardware")
        feedback = bb.read("feedback")

        with open("prompts/firmware.txt", "r") as f:
            template = f.read()

        prompt = template + f"""

Hardware:
{hardware}

Previous Feedback:
{feedback}
"""

        result = call_llm(prompt)

        firmware = clean_json_response(result)

        bb.write("firmware", firmware)

        print("[Firmware]", firmware)
        log_message("Firmware", firmware)