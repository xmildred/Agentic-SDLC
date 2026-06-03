import json
import os
from core.blackboard import Blackboard
from core.llm import call_llm
from core.utils import clean_json_response

print("=== Antigravity IoT Engineering Orchestrator ===")

def run_agent(agent_name, state_json):
    print(f"\n--- Running Agent: {agent_name} ---")
    
    try:
        with open(f"prompts/{agent_name}.txt", "r", encoding="utf-8") as f:
            template = f.read()
    except FileNotFoundError:
        print(f"Error: Prompt for {agent_name} not found.")
        return None
        
    prompt = template.replace("{state}", json.dumps(state_json, indent=2))
    
    result = call_llm(prompt)
    
    try:
        parsed_json = clean_json_response(result)
        return parsed_json
    except Exception as e:
        print(f"Error parsing JSON from {agent_name}: {e}")
        print(f"Raw output: {result}")
        return None

def save_project_files(project_name, bb_state):
    """Saves the blackboard state into separate files in the project directory."""
    project_dir = os.path.join("projects", project_name)
    os.makedirs(project_dir, exist_ok=True)
    
    goals = bb_state.get("technical_goals")
    if goals:
        with open(os.path.join(project_dir, "technical_goals.txt"), "w", encoding="utf-8") as f:
            f.write(str(goals))
            
    bom = bb_state.get("bom_and_pinmap")
    if bom:
        with open(os.path.join(project_dir, "hardware.json"), "w", encoding="utf-8") as f:
            if isinstance(bom, dict) or isinstance(bom, list):
                json.dump(bom, f, indent=2)
            else:
                f.write(str(bom))
                
    code = bb_state.get("source_code")
    if code:
        # Save as text since we don't know the exact language extension, or cpp
        with open(os.path.join(project_dir, "firmware.cpp"), "w", encoding="utf-8") as f:
            f.write(str(code))

def save_final_state(project_name, state):
    """Persists the full latest agent state for metrics and final decision review."""
    project_dir = os.path.join("projects", project_name)
    os.makedirs(project_dir, exist_ok=True)
    with open(os.path.join(project_dir, "final_state.json"), "w", encoding="utf-8") as f:
        json.dump(state, f, indent=2)

def main():
    bb = Blackboard()
    
    project_name = "Default_Project"
    user_input = "Battery powered smart security camera"
    
    if os.path.exists("input.txt"):
        with open("input.txt", "r", encoding="utf-8") as f:
            lines = f.readlines()
            wish_parts = []
            for line in lines:
                if line.startswith("project_name:"):
                    project_name = line.split("project_name:")[1].strip()
                elif line.startswith("customer_wish:"):
                    wish_parts.append(line.split("customer_wish:")[1].strip())
                elif wish_parts:
                    wish_parts.append(line.strip())
            
            if wish_parts:
                user_input = "\n".join(wish_parts).strip()
        
    print(f"Project Name: {project_name}")
    print(f"Initial User Input: \n{user_input}\n")
    current_state = {
        "current_agent": "system",
        "content": user_input,
        "shared_blackboard": bb.dump(),
        "iteration_count": 0,
        "assigned_to": "requirements_strategist"
    }
    
    current_agent = "requirements_strategist"
    iteration_count = 0
    
    while True:
        if current_agent in ["user", "system"]:
            save_final_state(project_name, current_state)
            if current_agent == "system":
                print(f"\nPIPELINE COMPLETED SUCCESSFULLY! Files saved to projects/{project_name}/")
                print("Final Approval Content:", current_state.get("content"))
            elif current_agent == "user":
                print(f"\nENGINEERING DEADLOCK OR USER INTERVENTION REQUIRED. Partial files saved to projects/{project_name}/")
                print("Report:", current_state.get("content"))
            break
            
        current_state["iteration_count"] = iteration_count
            
        new_state = run_agent(current_agent, current_state)
        
        if not new_state:
            print("Failed to get valid state from agent. Exiting.")
            break
            
        current_state = new_state
        current_agent = current_state.get("assigned_to")
        current_state["assigned_to"] = current_agent
        
        bb.update_from_json(current_state.get("shared_blackboard", {}))
        
        save_project_files(project_name, current_state.get("shared_blackboard", {}))
        save_final_state(project_name, current_state)
        
        print(f"[{current_state.get('current_agent')}] {current_state.get('content')}")
        print(f"Next assigned to: {current_agent}")
        
        if current_state.get("current_agent") == "master_auditor":
            iteration_count += 1
            print(f"\n--- Iteration {iteration_count} completed ---")

if __name__ == "__main__":
    main()
