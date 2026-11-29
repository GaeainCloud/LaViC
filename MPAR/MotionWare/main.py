import pandas as pd

file_name = 'Motion_Example.txt'
output_file_name = 'Extended_Mocked_Motion_Example.txt'

# Reading the file with a regex delimiter to handle spaces and/or tabs
df = pd.read_csv(file_name, sep='\s+', header=None)

try:
    # Find unique time steps
    time_steps = df[0].unique()

    # Define the range of new target IDs to create (e.g., 10, 11, 12, 13)
    new_target_ids = range(10, 30)  # Adjust the end value to include more targets

    for new_target_id in new_target_ids:
        # Go through each time step and insert a row for the current new target
        for time in time_steps:
            # Find the index of the last entry for the previous target ID for the current time step
            # For the first new target (10), this will be target 9. For subsequent targets, it will be the last created mock target.
            index_last_entry = df[(df[0] == time) & (df[1] == new_target_id - 1)].index[-1]

            # Create a new entry for the current target ID based on the previous target's last entry
            new_entry = df.loc[index_last_entry].copy()
            new_entry[1] = new_target_id  # Set the new target ID
            new_entry[[5, 6, 7]] += 2000  # Adjust position values for the mock

            # Increment index by 1 to insert after the last entry of the previous target ID
            insert_index = index_last_entry + 1

            # Insert the new entry into the DataFrame
            df = pd.concat([df.iloc[:insert_index], pd.DataFrame([new_entry]), df.iloc[insert_index:]]).reset_index(
                drop=True)

    # Convert columns that should be integers
    df[1] = df[1].astype(int)

    # Save the modified DataFrame to a new file in the current directory
    df.to_csv(output_file_name, sep='\t', index=False, header=None)
    print(f"Data saved to {output_file_name}")
except Exception as e:
    print(f"Unexpected error: {e}")
