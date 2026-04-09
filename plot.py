import pandas as pd
import matplotlib.pyplot as plt

def calculate_rtos(rtt_samples):
    rto_default = []
    rto_modified = []

    # Constants from the paper
    alpha_0 = 1/8
    beta_0 = 1/4
    min_rto = 50.0
    initial_rto = 200.0

    if len(rtt_samples) == 0:
        return rto_default, rto_modified

    # Initialization
    srtt_std = rtt_samples[0]
    rttvar_std = rtt_samples[0] / 2
    rto_default.append(initial_rto)

    srtt_mod = rtt_samples[0]
    rttvar_mod = rtt_samples[0] / 2
    rto_modified.append(initial_rto)

    # Process all samples
    for i in range(1, len(rtt_samples)):
        rtt = rtt_samples[i]
        rtt_prev = rtt_samples[i-1]

        # --- Traditional Algorithm (rto_default) ---
        srtt_std = (1 - alpha_0) * srtt_std + alpha_0 * rtt
        rttvar_std = (1 - beta_0) * rttvar_std + beta_0 * abs(srtt_std - rtt)
        rto_std = srtt_std + 4 * rttvar_std
        rto_default.append(max(rto_std, min_rto))

        # --- Improved Algorithm (rto_modified) ---
        # Calculate k (rate of change)
        if rtt_prev == 0:
            k = 0
        else:
            k = abs((rtt - rtt_prev) / rtt_prev)

        # Bounded by 1.0 according to the paper
        if k > 1.0:
            k = 1.0

        alpha_m = alpha_0 * (1 + k)
        beta_m = beta_0 * (1 - k)

        srtt_mod = (1 - alpha_m) * srtt_mod + alpha_m * rtt
        rttvar_mod = (1 - beta_m) * rttvar_mod + beta_m * abs(srtt_mod - rtt)
        rto_mod = srtt_mod + 4 * rttvar_mod
        rto_modified.append(max(rto_mod, min_rto))

    return rto_default, rto_modified

def plot_data(csv_file, title, output_filename):
    # Load the data
    try:
        df = pd.read_csv(csv_file)
        rtt_samples = df['rtt'].values
    except FileNotFoundError:
        print(f"Error: Could not find {csv_file}")
        return

    # Calculate RTO values
    rto_default, rto_modified = calculate_rtos(rtt_samples)

    # Plotting setup
    plt.figure(figsize=(12, 6), dpi=120)

    # Plot lines with specific colors to match the paper
    plt.plot(rtt_samples, label='rtt', linewidth=2.0, color='#1f77b4')
    plt.plot(rto_default, label='rto_default', linewidth=2.0, color='#d62728')
    plt.plot(rto_modified, label='rto_modified', linewidth=2.0, color='#9467bd')

    # Formatting
    plt.title(title, fontsize=14)
    plt.xlabel('Sample index', fontsize=12)
    plt.ylabel('Milliseconds (ms)', fontsize=12)
    plt.grid(True, linestyle=':', alpha=0.6)
    plt.legend(loc='upper right', fontsize=11)

    plt.tight_layout()
    plt.savefig(output_filename)
    print(f"Saved {output_filename} successfully!")
    plt.show()

# Generate both plots
plot_data('scratch/output/rapid_increase_rtt.csv', 'RTT and RTO comparison - Rapid Increase', 'plot_rapid_increase.png')
plot_data('scratch/output/rapid_decrease_rtt.csv', 'RTT and RTO comparison - Rapid Decrease', 'plot_rapid_decrease.png')
