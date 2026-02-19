#!/usr/bin/env python3
"""
Private Checker for csieNotes Server
Covers Advanced locking and multi-server cases
"""

import subprocess
import socket
import time
import shutil
import sys
import os
import threading
import glob
import filecmp
from argparse import ArgumentParser

timeout = 0.5  # 進一步增加超時時間
executable = ["server"]
testpath = "private_testcases"

parser = ArgumentParser()
parser.add_argument("-t", "--task", choices=["multi_read", "multi_update", "multi_server", "locking", "granular"], nargs="+")
args = parser.parse_args()

class Checker():
    def __init__(self):
        self.score = 0
        self.punishment = 0
        self.fullscore = sum(scores)
        self.io = sys.stderr

    def file_miss(self, files):
        return len(set(files) - set(os.listdir(".")))

    def run(self):
        blue("Checking executable file ...", self.io)
        
        # Check if server executable exists
        if self.file_miss(executable):
            red("Server executable not found", self.io)
            exit()

        # Run test cases directly
        for t in testcases:
            self.score += t(self.io)

        self.score = max(0, self.score - self.punishment)
        blue(f"Final score: {round(self.score, 2)} / {self.fullscore}", self.io)

class CsieNotesServer():
    def __init__(self, port, server_id=0):
        self.port = port
        self.server_id = server_id
        self.p = None
        self.start_server()

    def start_server(self):
        """Start server with retry mechanism"""
        max_retries = 3
        for attempt in range(max_retries):
            try:
                self.p = subprocess.Popen(["./server", str(self.port)],
                                         stderr=subprocess.DEVNULL,
                                         stdout=subprocess.DEVNULL)
                time.sleep(timeout * 3)  # 增加伺服器啟動等待時間
                
                # Test if server is actually running
                if self.is_server_ready():
                    return
                else:
                    if self.p:
                        self.p.terminate()
                        self.p.wait()
            except Exception as e:
                if self.p:
                    self.p.terminate()
                    self.p.wait()
                if attempt == max_retries - 1:
                    raise Exception(f"Server {self.server_id} failed to start: {e}")
                time.sleep(1.0)  # 增加重試間隔

    def is_server_ready(self):
        """Check if server is ready to accept connections"""
        try:
            sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            sock.settimeout(2.0)
            result = sock.connect_ex(("127.0.0.1", self.port))
            sock.close()
            return result == 0
        except:
            return False

    def exit(self):
        try:
            if self.p:
                self.p.terminate()
                self.p.wait(timeout=3)
        except subprocess.TimeoutExpired:
            if self.p:
                self.p.kill()
                self.p.wait()
        except Exception:
            if self.p:
                self.p.kill()
                self.p.wait()

class CsieNotesClient():
    def __init__(self, port, client_id=0):
        self.port = port
        self.client_id = client_id
        self.sock = None
        self.connected = False

    def connect(self, timeout=3.0):  # 增加連接超時時間
        try:
            self.sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.sock.settimeout(timeout)
            self.sock.connect(("127.0.0.1", self.port))
            self.connected = True
            return True
        except Exception as e:
            self.connected = False
            return False

    def send_command(self, command):
        try:
            if not self.connected:
                return False
            # 確保命令以換行結束
            if not command.endswith('\n'):
                command += '\n'
            self.sock.sendall(command.encode())
            return True
        except Exception:
            self.connected = False
            return False

    def receive_response(self, timeout=2.0):
        try:
            if not self.connected:
                return None
            self.sock.settimeout(timeout)
            data = self.sock.recv(4096)
            if data:
                return data.decode("utf-8", errors="ignore")
            else:
                self.connected = False
                return None
        except socket.timeout:
            return ""  # 空字符串表示超時但沒有數據
        except Exception:
            self.connected = False
            return None

    def disconnect(self):
        try:
            if self.sock:
                self.sock.close()
        except:
            pass
        self.connected = False

def red(str_, io): print("\33[31m" + str_ + "\33[0m", file=io)
def green(str_, io): print("\33[32m" + str_ + "\33[0m", file=io)
def yellow(str_, io): print("\33[33m" + str_ + "\33[0m", file=io)
def blue(str_, io): print("\033[34m" + str_ + "\033[0m", file=io)
def purple(str_, io): print("\033[35m" + str_ + "\033[0m", file=io)

def find_empty_port():
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.bind(("localhost", 0))
    _, port = s.getsockname()
    s.close()
    return port

def setup_test_environment(testcase="P1"):
    """Setup test environment with proper files"""
    try:
        # Copy test files
        if os.path.exists(f"{testpath}/{testcase}"):
            # Remove existing files
            for f in ["index", "note.txt"]:
                if os.path.exists(f):
                    os.remove(f)
            
            # Copy new files
            if os.path.exists(f"{testpath}/{testcase}/index"):
                shutil.copy2(f"{testpath}/{testcase}/index", "./index")
            if os.path.exists(f"{testpath}/{testcase}/note.txt"):
                shutil.copy2(f"{testpath}/{testcase}/note.txt", "./note.txt")
        return True
    except Exception as e:
        print(f"Setup failed: {e}")
        return False

def read_input_file(filepath):
    """Read input commands from .in file"""
    try:
        with open(filepath, 'r') as f:
            content = f.read()
        lines = content.split('\n')
        commands = []
        for line in lines:
            if line.strip(): 
                # 確保每行以換行結束
                if not line.endswith('\n'):
                    line += '\n'
                commands.append(line)
        return commands
    except:
        return []

def read_expected_output(filepath):
    """Read expected output from .out file"""
    try:
        with open(filepath, 'r') as f:
            return f.read().strip()
    except:
        return ""

def compare_files(file1, file2):
    """Compare two files and return True if they are identical"""
    try:
        with open(file1, 'r') as f1, open(file2, 'r') as f2:
            content1 = f1.read().strip()
            content2 = f2.read().strip()
            return content1 == content2
    except:
        return False

def compare_index_files(file1, file2):
    """Compare two index files (binary files)"""
    try:
        with open(file1, 'rb') as f1, open(file2, 'rb') as f2:
            content1 = f1.read()
            content2 = f2.read()
            return content1 == content2
    except:
        return False

def execute_commands_on_client(client, commands, command_timeout=3.0):
    """Execute a list of commands on a client and collect responses"""
    responses = []
    for cmd in commands:
        # 確保命令有正確的換行
        if not cmd.endswith('\n'):
            cmd += '\n'
            
        if not client.send_command(cmd):
            responses.append("SEND_FAILED")
            break

        # 對於 update 命令，成功時不應該有回應
        if cmd.lower().startswith("update"):
            # 等待一小段時間，檢查是否有錯誤回應
            time.sleep(0.2)  # 增加等待時間
            try:
                client.sock.settimeout(1.0)
                data = client.sock.recv(1024, socket.MSG_DONTWAIT)
                if data:
                    # 如果有數據，說明可能是錯誤訊息
                    responses.append(data.decode("utf-8", errors="ignore").strip())
                else:
                    # 沒有數據，這是正常的 update 成功情況
                    responses.append("UPDATE_SUCCESS_NO_RESPONSE")
            except socket.timeout:
                # 超時表示沒有錯誤，update 成功
                responses.append("UPDATE_SUCCESS_NO_RESPONSE")
            except BlockingIOError:
                # 沒有數據可讀，update 成功
                responses.append("UPDATE_SUCCESS_NO_RESPONSE")
            except Exception as e:
                # 其他錯誤
                responses.append(f"UPDATE_ERROR: {str(e)}")
        
        elif cmd.strip().lower() == "exit":
            try:
                client.sock.settimeout(1.0)
                data = client.sock.recv(1)
                if data == b"":
                    responses.append("CONNECTION_CLOSED")
                else:
                    responses.append("EXIT_FAILED_DATA_RECEIVED")
            except socket.timeout:
                responses.append("EXIT_FAILED_TIMEOUT")
            except (ConnectionResetError, ConnectionAbortedError, OSError):
                responses.append("CONNECTION_CLOSED")
            except Exception as e:
                responses.append(f"EXIT_ERROR: {str(e)}")
            break
        else:
            # 對於 read 和其他命令，正常等待回應
            resp = client.receive_response(timeout=command_timeout)
            if resp is not None:
                responses.append(resp.strip() if resp else "EMPTY_RESPONSE")
            else:
                responses.append("NO_RESPONSE")
    return responses

def execute_private_testcase_from_file(testcase_name, testcase_dir, io, max_score, 
                                      num_servers=1, timeout_seconds=20.0):  # 增加總體超時時間
    """Execute a private test case with multiple servers and complex scenarios"""
    purple(f"===== Private Test: {testcase_name} =====", io)
    
    # Check if testcase directory exists
    if not os.path.exists(f"{testpath}/{testcase_dir}"):
        red(f"|- Testcase directory {testpath}/{testcase_dir} does not exist", io)
        yellow("|- Please run generate_private_testdata.py first", io)
        return 0
    
    # Check for multiple input files 
    input_pattern = f"{testpath}/{testcase_dir}/testcase-{testcase_dir.lower()}*.in"
    input_files = sorted(glob.glob(input_pattern))
    
    # Fallback to single file pattern if no files found
    if not input_files:
        input_files = [f"{testpath}/{testcase_dir}/testcase-{testcase_dir.lower()}.in"]
    
    expected_output_file = f"{testpath}/{testcase_dir}/testcase-{testcase_dir.lower()}.out"
    expected_note_file = f"{testpath}/{testcase_dir}/expected_note.txt"
    expected_index_file = f"{testpath}/{testcase_dir}/expected_index"
    
    # Read all input commands for multiple clients
    all_commands = []
    for input_file in input_files:
        commands = read_input_file(input_file)
        if commands:
            all_commands.append(commands)
        else:
            red(f"|- Failed to read input file: {input_file}", io)
            return 0
    
    if not all_commands:
        red(f"|- No valid input files found", io)
        return 0
    
    expected_output = read_expected_output(expected_output_file)
    
    # Setup test environment with files from this testcase
    if not setup_test_environment(testcase_dir):
        red(f"|- Failed to setup test environment for {testcase_dir}", io)
        return 0
    
    # Start multiple servers
    servers = []
    server_ports = []
    try:
        for i in range(num_servers):
            port = find_empty_port()
            server = CsieNotesServer(port, server_id=i)
            servers.append(server)
            server_ports.append(port)
            yellow(f"|- Started server {i} on port {port}", io)
    except Exception as e:
        red(f"|- Failed to start servers: {e}", io)
        for server in servers:
            server.exit()
        return 0
    
    current_score = 0
    
    try:
        # 先等待所有伺服器完全啟動
        time.sleep(1.0)
        
        # Distribute clients across servers (round-robin)
        all_responses = []
        threads = []
        results_lock = threading.Lock()
        stop_event = threading.Event()
        
        def client_worker(client_id, commands, server_port):
            if stop_event.is_set():
                return
                
            # 為每個客戶端添加隨機延遲，避免同時連接
            time.sleep(client_id * 0.1)
            
            client = CsieNotesClient(server_port, client_id)
            if client.connect(timeout=5.0):  # 增加連接超時時間
                yellow(f"|- Client {client_id} connected successfully to port {server_port}", io)
                responses = execute_commands_on_client(client, commands, command_timeout=5.0)
                with results_lock:
                    all_responses.append((client_id, responses))
                client.disconnect()
            else:
                red(f"|- Client {client_id} failed to connect to port {server_port}", io)
                with results_lock:
                    all_responses.append((client_id, ["CONNECT_FAILED"]))
        
        # Start all clients concurrently
        start_time = time.time()
        for i, commands in enumerate(all_commands):
            if stop_event.is_set():
                break
            server_idx = i % num_servers
            thread = threading.Thread(target=client_worker, 
                                    args=(i, commands, server_ports[server_idx]))
            thread.daemon = True
            threads.append(thread)
            thread.start()
        
        # Wait for all clients to finish with timeout
        for thread in threads:
            if stop_event.is_set():
                break
            remaining_time = timeout_seconds - (time.time() - start_time)
            if remaining_time <= 0:
                red(f"|- Multi-client test timed out after {timeout_seconds} seconds", io)
                stop_event.set()
                break
            thread.join(timeout=min(remaining_time, 1.0))
        
        # 如果有線程還在運行，強制結束
        alive_threads = [t for t in threads if t.is_alive()]
        if alive_threads:
            red(f"|- {len(alive_threads)} client threads still alive after timeout, forcing exit", io)
            stop_event.set()
        
        # Give servers some time to process all requests
        time.sleep(2.0)
        
        # Combine responses from all clients
        all_responses.sort(key=lambda x: x[0])
        combined_responses = []
        for client_id, responses in all_responses:
            combined_responses.extend(responses)
        
        # 過濾回應：移除 UPDATE_SUCCESS_NO_RESPONSE 和 CONNECTION_CLOSED
        filtered_responses = []
        for r in combined_responses:
            if r == "UPDATE_SUCCESS_NO_RESPONSE":
                continue  # 成功的 update 不應該有輸出
            elif r == "CONNECTION_CLOSED":
                continue  # 連接關閉是正常的
            elif r and r != "EMPTY_RESPONSE":
                filtered_responses.append(r)
        
        actual_output = "\n".join(filtered_responses)
        full_output = "\n".join(combined_responses)
        
        # 統計連接失敗的客戶端
        connect_failures = sum(1 for r in combined_responses if "CONNECT_FAILED" in r)
        if connect_failures > 0:
            red(f"|- {connect_failures} clients failed to connect", io)
        
        # Compare with expected output
        output_matches = True
        if expected_output:
            # 對於複雜測試，檢查預期輸出是否在實際輸出中
            expected_lines = [line.strip() for line in expected_output.split('\n') if line.strip()]
            actual_lines = [line.strip() for line in actual_output.split('\n') if line.strip()]
            
            # 檢查所有預期行是否都在實際輸出中
            missing_lines = []
            for expected_line in expected_lines:
                found = False
                for actual_line in actual_lines:
                    if expected_line in actual_line:
                        found = True
                        break
                if not found:
                    missing_lines.append(expected_line)
            
            if missing_lines:
                output_matches = False
                red(f"|- Output mismatch - missing lines: {missing_lines}", io)
                yellow(f"   Expected: {expected_output}", io)
                yellow(f"   Actual: {actual_output}", io)
            else:
                yellow(f"|- Output matches expected", io)
        else:
            # 對於沒有特定輸出期望的測試
            failed_connections = sum(1 for r in combined_responses if "CONNECT_FAILED" in r)
            unexpected_errors = sum(1 for r in combined_responses if "ERROR" in r or "FAILED" in r)
            
            if failed_connections > 0:
                output_matches = False
                red(f"|- {failed_connections} clients had connection issues", io)
            elif unexpected_errors > 0:
                output_matches = False
                red(f"|- {unexpected_errors} unexpected errors occurred", io)
                yellow(f"   Full output: {full_output}", io)
            else:
                yellow(f"|- All commands executed successfully", io)
        
        # Compare note.txt if expected_note.txt exists
        note_matches = True
        if os.path.exists(expected_note_file):
            if os.path.exists("note.txt"):
                if compare_files("note.txt", expected_note_file):
                    yellow(f"|- note.txt matches expected", io)
                else:
                    note_matches = False
                    red(f"|- note.txt: does not match expected", io)
            else:
                note_matches = False
                red(f"|- note.txt: file not found after test", io)
        else:
            yellow(f"|- No expected_note.txt provided, skipping note comparison", io)
        
        # Compare index if expected_index exists
        index_matches = True
        if os.path.exists(expected_index_file):
            if os.path.exists("index"):
                if compare_index_files("index", expected_index_file):
                    yellow(f"|- index file matches expected", io)
                else:
                    index_matches = False
                    red(f"|- index: does not match expected", io)
            else:
                index_matches = False
                red(f"|- index: file not found after test", io)
        else:
            yellow(f"|- No expected_index provided, skipping index comparison", io)
        
        # Determine final score
        if output_matches and note_matches and index_matches and connect_failures == 0:
            green(f"Private Test: {testcase_name} - passed", io)
            current_score = max_score
        else:
            red(f"Private Test: {testcase_name} - failed", io)
            current_score = 0
        
    except Exception as e:
        red(f"|- Test execution error: {e}", io)
        import traceback
        traceback.print_exc()
        current_score = 0
    finally:
        # Stop all servers
        for server in servers:
            server.exit()

    return current_score

# ================= PRIVATE TEST CASES =================

def test_multiple_clients_read(io):
    """Multiple clients reading from single server"""
    score = execute_private_testcase_from_file("Multiple Clients Read", "P1", io, 0.5, num_servers=1)
    return score

def test_multiple_clients_update(io):
    """Multiple clients updating on single server with file locking"""
    score = execute_private_testcase_from_file("Multiple Clients Update", "P2", io, 0.5, num_servers=1)
    return score

def test_multiple_servers_basic(io):
    """Basic multi-server scenario"""
    score = execute_private_testcase_from_file("Multiple Servers Basic", "P3", io, 0.5, num_servers=2)
    return score

def test_whole_file_locking(io):
    """Test whole-file locking behavior"""
    score = execute_private_testcase_from_file("Whole File Locking", "P4", io, 0.5, num_servers=2)
    return score

def test_granular_locking(io):
    """Test granular locking for individual paragraphs"""
    score = execute_private_testcase_from_file("Granular Locking", "P5", io, 1.0, num_servers=3, timeout_seconds=25.0)
    return score

# ================= MAIN EXECUTION =================

# Test configuration for private tests
testcases = [
    test_multiple_clients_read,
    test_multiple_clients_update,
    test_multiple_servers_basic,
    test_whole_file_locking,
    test_granular_locking
]
scores = [0.5, 0.5, 0.5, 0.5, 1.0]

if __name__ == '__main__':
    index = {
        "multi_read": 0,
        "multi_update": 1,
        "multi_server": 2,
        "locking": 3,
        "granular": 4
    }

    if args.task is not None:
        task = []
        for t in args.task:
            task.append(index[t])
        task.sort()
        testcases = [testcases[i] for i in task]
        scores = [scores[i] for i in task]

    # Create private testcases directory if it doesn't exist
    if not os.path.exists(testpath):
        os.makedirs(testpath)
        yellow(f"Created {testpath} directory. Please run generate_private_testdata.py to create test cases.", sys.stderr)

    Checker().run()
