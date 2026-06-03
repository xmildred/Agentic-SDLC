import os
import json
from core.llm import call_llm

MEGA_PROMPT = """You are an expert Full-Stack IoT Engineer. Your goal is to design a complete, end-to-end IoT system based on the user's raw input in a single generation. 

Unlike a multi-agent system, you do not have external feedback loops. You must internalize all engineering roles and output a perfectly balanced design in one shot. You must carefully balance conflicting constraints: if you choose heavy encryption, ensure the hardware has enough RAM; if you write deep-sleep code, ensure the hardware supports it.

Follow these steps internally before generating your response:
1. Requirements Strategy: Translate the user's raw prompt into clear technical goals.
2. Hardware Architecture: Select physical components (MCU, Battery, Sensors). Generate a detailed BOM and Pin Map.
3. Firmware Engineering: Write compilable C++ source code that strictly adheres to the physical I/O limits.
4. Security Audit: Evaluate your own code and hardware choices for vulnerabilities.
5. System Cross-Validation: Perform a final check to ensure your software does not violate physical laws (Memory Overflow, Pin Exhaustion, or Power Deficit).

You must output ONLY a raw JSON object matching the exact schema below. No markdown blocks like ```json, no conversational text.

CRITICAL JSON Output Format:
{
  "engineer_reasoning": "...",
  "technical_goals": "...",
  "bom_and_pinmap": "...",
  "source_code": "...",
  "security_assessment": "PASS or FAIL...",
  "cross_validation_notes": "..."
}"""

def run_single_agent(user_input):
    print("Running Single-Agent Baseline...")
    
    # Construct the final prompt
    full_prompt = f"{MEGA_PROMPT}\n\nUser Input:\n{user_input}"
    
    print("Calling LLM...")
    response_text = call_llm(full_prompt)
    
    # Clean up response if the LLM still outputs markdown blocks
    clean_json = response_text.strip()
    if clean_json.startswith("```json"):
        clean_json = clean_json[7:]
    elif clean_json.startswith("```"):
        clean_json = clean_json[3:]
    if clean_json.endswith("```"):
        clean_json = clean_json[:-3]
        
    clean_json = clean_json.strip()
    
    try:
        output_data = json.loads(clean_json)
    except json.JSONDecodeError as e:
        print(f"Failed to parse JSON response: {e}")
        print("Raw response:")
        print(response_text)
        # Attempt to save the raw output anyway for debugging
        output_data = {"error": "Invalid JSON format returned by LLM", "raw_response": response_text}
    
    # Ensure workspace/Projects directory exists
    output_dir = os.path.join("workspace", "Projects")
    os.makedirs(output_dir, exist_ok=True)
    
    # Save the raw JSON
    json_output_file = os.path.join(output_dir, "single_agent_output.json")
    print(f"Saving JSON output to {json_output_file}...")
    with open(json_output_file, "w", encoding="utf-8") as f:
        json.dump(output_data, f, indent=4)
        
    # Save a readable Markdown version
    md_output_file = os.path.join(output_dir, "single_agent_output.md")
    print(f"Saving readable Markdown output to {md_output_file}...")
    with open(md_output_file, "w", encoding="utf-8") as f:
        f.write("# Single-Agent Baseline Output\n\n")
        for key, value in output_data.items():
            f.write(f"## {key.replace('_', ' ').title()}\n\n")
            if key == "source_code" and not value.startswith("```"):
                f.write(f"```cpp\n{value}\n```\n\n")
            else:
                f.write(f"{value}\n\n")
    
    print("Done!")

if __name__ == "__main__":
    test_input = "project_name: Door_Chime and customer_wish: A simple device with a magnetic door sensor and a buzzer. When the door opens, the buzzer sounds for 5 seconds."
    run_single_agent(test_input)
