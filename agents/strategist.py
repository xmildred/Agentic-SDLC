from core.llm import call_llm
from core.utils import clean_json_response
from core.logger import log_message

class Strategist:

    def run(self, bb, user_input):

        with open("prompts/strategist.txt", "r") as f:
            template = f.read()

        prompt = template + f"\n\nUser Request:\n{user_input}"

        result = call_llm(prompt)

        requirements = clean_json_response(result)

        bb.write("requirements", requirements)

        print("[Strategist]", requirements)
        log_message("Strategist", requirements)