#!/bin/bash

# Array to store errors
errors=()

# Define the array with the STDPOOL_POLICY values
policies=("FF" "BF" "NF")


# Loop over each policy
for policy in "${policies[@]}"; do
  # Replace the value of STDPOOL_POLICY in Makefile.config
  sed -i "s/^STDPOOL_POLICY=.*/STDPOOL_POLICY=$policy/" Makefile.config
  # Iterate over all .in files in the tests subdirectory
  for test_file in tests/*.in; do
    # Extract the base name of the test file
    base_name=$(basename "$test_file" .in)
    
    # Execute the make command with the current test file in silent mode
  echo "Running tests/$base_name using policy $policy"
    make -B "tests/$base_name.test" > /dev/null 2>&1
    
    # Check if the make command failed
    if [ $? -ne 0 ]; then
      echo -e "\033[0;31mError with tests/$base_name using policy $policy and alignment $alignment\033[0m"
      errors+=("Error with tests/$base_name using policy $policy")
    fi
  done
  
done

# Display errors if any
if [ ${#errors[@]} -ne 0 ]; then
  echo "Errors encountered:"
  for error in "${errors[@]}"; do
    echo -e "\033[0;31m$error\033[0m"
  done
else
  echo "All tests executed successfully."
fi