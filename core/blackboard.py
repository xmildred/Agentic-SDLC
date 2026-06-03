class Blackboard:
    def __init__(self):
        # Initialize with the schema required by the IoT Orchestrator
        self.state = {
            "technical_goals": None,
            "bom_and_pinmap": None,
            "source_code": None,
            "security_status": "PENDING"
        }

    def write(self, key, value):
        if key in self.state:
            self.state[key] = value
        else:
            print(f"Warning: Trying to write unknown key '{key}' to Blackboard.")

    def read(self, key):
        return self.state.get(key)
    
    def update_from_json(self, json_data):
        """Updates the blackboard state based on the shared_blackboard block from the agent."""
        if not json_data:
            return
        for k in self.state.keys():
            if k in json_data:
                self.state[k] = json_data[k]

    def dump(self):
        return self.state