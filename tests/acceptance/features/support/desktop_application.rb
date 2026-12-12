require 'date'
require 'fileutils'
require 'open3'
require 'tmpdir'

class DesktopApplication
  TIMEOUT_SECONDS = 10
  FIXTURE = File.expand_path('../../fixtures/acceptance.eqz', __dir__)
  EXECUTABLE = File.expand_path('../../../../supereqonomize', __dir__)

  def start
    executable = File.expand_path(ENV.fetch('SUPEREQONOMIZE_BIN', EXECUTABLE))
    raise "Build the application first. Executable not found: #{executable}" unless File.executable?(executable)
    raise 'Run Cucumber under xvfb-run to provide an X11 display.' if ENV['DISPLAY'].to_s.empty?

    @profile = Dir.mktmpdir('supereqonomize-acceptance-')
    @log = File.join(@profile, 'application.log')
    document = File.join(@profile, File.basename(FIXTURE))
    FileUtils.cp(FIXTURE, document)
    @pid = Process.spawn(profile_environment, executable, document, out: @log, err: [:child, :out])

    title = "^#{Regexp.escape(File.basename(document))}"
    @window = wait_for('the test document window') do
      fail_with_log("The application exited before opening the document (#{@status}).") if exit_status
      output, _, status = Open3.capture3('xdotool', 'search', '--all', '--onlyvisible',
                                        '--pid', @pid.to_s, '--name', title)
      output.lines.first&.strip if status.success?
    end
  end

  def press(shortcut)
    run_xdotool('windowfocus', @window)
    run_xdotool('key', '--clearmodifiers', shortcut)
  end

  def screenshot(filename, target: @window)
    path = File.join(@profile, filename)
    output, status = Open3.capture2e('import', '-window', target, path)
    raise "Screenshot capture failed: #{output.strip}" unless status.success? && File.size?(path)

    path
  end

  def log_path
    @log if @log && File.file?(@log)
  end

  def expect_successful_exit
    status = wait_for('the application to exit') { exit_status }
    fail_with_log("The application exited unsuccessfully (#{status}).") unless status.success?
  end

  def close
    if @pid && !exit_status
      begin
        Process.kill('TERM', @pid)
        deadline = monotonic_time + 2
        sleep 0.05 until exit_status || monotonic_time >= deadline
        Process.kill('KILL', @pid) unless exit_status
      rescue Errno::ESRCH
        # The child exited while being stopped.
      ensure
        Process.waitpid(@pid) unless @status
      end
    end
  ensure
    FileUtils.remove_entry(@profile) if @profile
  end

  private

  def profile_environment
    config_dir = File.join(@profile, 'config', 'Eqonomize')
    runtime_dir = File.join(@profile, 'runtime')
    FileUtils.mkdir_p(config_dir)
    Dir.mkdir(runtime_dir, 0o700)

    # Keep background update checks from interrupting the test window.
    today = Date.today.iso8601
    File.write(File.join(config_dir, 'eqonomize.conf'), <<~INI)
      [GeneralOptions]
      lastVersionCheck=#{today}
      lastExchangeRatesUpdateTry=#{today}
    INI

    {
      'QT_QPA_PLATFORM' => 'xcb',
      'XDG_CONFIG_HOME' => File.dirname(config_dir),
      'XDG_DATA_HOME' => File.join(@profile, 'data'),
      'XDG_CACHE_HOME' => File.join(@profile, 'cache'),
      'XDG_RUNTIME_DIR' => runtime_dir,
      'TMPDIR' => @profile
    }
  end

  def run_xdotool(*arguments)
    output, status = Open3.capture2e('xdotool', *arguments)
    fail_with_log("xdotool #{arguments.first} failed: #{output.strip}") unless status.success?
  end

  def exit_status
    @status ||= Process.waitpid2(@pid, Process::WNOHANG)&.last
  end

  def wait_for(description)
    deadline = monotonic_time + TIMEOUT_SECONDS
    loop do
      result = yield
      return result if result
      fail_with_log("Timed out waiting for #{description}.") if monotonic_time >= deadline

      sleep 0.1
    end
  end

  def monotonic_time
    Process.clock_gettime(Process::CLOCK_MONOTONIC)
  end

  def fail_with_log(message)
    log = File.file?(@log) ? File.readlines(@log).last(20).join : ''
    raise [message, log].reject(&:empty?).join("\n")
  end
end
