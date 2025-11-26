#!/bin/bash

# Array to store errors
errors=()

# Define the array with the STDPOOL_POLICY values
policies=("FF" "BF" "NF")

# Define the array with the MEM_ALIGN values
alignments=(2 4 8 16 32 64)

# Loop over each policy
for policy in "${policies[@]}"; do
  # Replace the value of STDPOOL_POLICY in Makefile.config
  sed -i "s/^STDPOOL_POLICY=.*/STDPOOL_POLICY=$policy/" Makefile.config
  
  # Loop over each alignment
  for alignment in "${alignments[@]}"; do
    # Replace the value of MEM_ALIGN in Makefile.config
    sed -i "s/^MEM_ALIGN=.*/MEM_ALIGN=$alignment/" Makefile.config
    
    # Iterate over all .in files in the tests subdirectory
    for test_file in tests/*.in; do
      # Extract the base name of the test file
      base_name=$(basename "$test_file" .in)
      
      # Execute the make command with the current test file in silent mode
      echo "Running tests/$base_name using policy $policy and alignment $alignment"
      make -B "tests/$base_name.test" > /dev/null 2>&1
      
      # Check if the make command failed
      if [ $? -ne 0 ]; then
        # Print the error message in red
        echo -e "\033[0;31mError with tests/$base_name using policy $policy and alignment $alignment\033[0m"
        errors+=("Error with tests/$base_name using policy $policy and alignment $alignment")
      fi
    done
  done
done

# Display errors if any
if [ ${#errors[@]} -ne 0 ]; then
  echo "Errors encountered:"
  for error in "${errors[@]}"; do
    # Print each error message in red
    echo -e "\033[0;31m$error\033[0m"
  done
else
  echo "All tests executed successfully."
fi
