from core.llm import call_llm
from core.utils import clean_json_response
from core.logger import log_message

class HardwareAgent:

    def run(self, bb):

        requirements = bb.read("requirements")

        with open("prompts/hardware.txt", "r") as f:
            template = f.read()

        prompt = template + f"\n\nRequirements:\n{requirements}"

        result = call_llm(prompt)

        hardware = clean_json_response(result)

        bb.write("hardware", hardware)

        print("[Hardware]", hardware)
        log_message("Hardware", hardware)