from core.logger import log_message


class MasterAgent:

    def run(self, bb):

        hw = bb.read("hardware")
        fw = bb.read("firmware")
        sec = bb.read("security")

        ram_available = hw.get("ram_mb", 0)
        memory_usage = fw.get("memory_usage", 0)

        try:
            ram_available = int(ram_available)
        except:
            ram_available = 0

        try:
            memory_usage = int(memory_usage)
        except:
            memory_usage = 9999

        if memory_usage > ram_available:
            print("[Master] Memory overflow")

            bb.write("feedback", "MEMORY_OVERFLOW")

            decision = "REJECT_FIRMWARE"

            log_message("Master", decision)

            return decision

        if sec.get("security_status") != "PASS":
            print("[Master] Security failed")

            bb.write("feedback", "SECURITY_FAILURE")

            decision = "REJECT_SECURITY"

            log_message("Master", decision)

            return decision

        decision = "APPROVED"

        log_message("Master", decision)

        return decision