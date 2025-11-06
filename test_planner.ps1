# Test QueryPlanner Integration
# This script tests the executor with QueryPlanner and timing measurements

Write-Host "Testing QueryPlanner Integration..." -ForegroundColor Cyan
Write-Host ""

# Clean up old data
if (Test-Path "data") {
    Remove-Item -Recurse -Force "data"
}
New-Item -ItemType Directory -Path "data" | Out-Null

# Array of commands to execute
$commands = @(
    "CREATE TABLE employees name:TEXT,age:INT,department:TEXT",
    "INSERT INTO employees Alice,30,Engineering",
    "INSERT INTO employees Bob,25,Marketing",
    "INSERT INTO employees Charlie,35,Engineering",
    "INSERT INTO employees Diana,28,Sales",
    "INSERT INTO employees Eve,32,Engineering",
    "SELECT FROM employees",
    "SELECT FROM employees WHERE department = Engineering",
    "BUILD INDEX employees department",
    "SELECT FROM employees WHERE department = Engineering",
    "SELECT FROM employees WHERE name = Alice",
    "exit"
)

# Execute each command
$process = Start-Process -FilePath ".\build\mini-sql-db.exe" -PassThru -NoNewWindow -RedirectStandardInput "temp_input.txt" -RedirectStandardOutput "temp_output.txt" -Wait

# Write commands to temp file
$commands -join "`n" | Out-File -FilePath "temp_input.txt" -Encoding ASCII

# Wait a bit and kill process
Start-Sleep -Seconds 2
if (!$process.HasExited) {
    Stop-Process -Id $process.Id -Force
}

# Display output
Get-Content "temp_output.txt"

# Cleanup
Remove-Item "temp_input.txt" -ErrorAction SilentlyContinue
Remove-Item "temp_output.txt" -ErrorAction SilentlyContinue

Write-Host ""
Write-Host "Test completed!" -ForegroundColor Green
