require 'date'
require 'fileutils'
require 'json'
require 'open3'
require 'tmpdir'

class DesktopApplication
  TIMEOUT_SECONDS = 10
  FIXTURES = File.expand_path('../../fixtures', __dir__)
  DRIVER = File.expand_path('../../../../build/acceptance-driver', __dir__)
  EXECUTABLE = File.expand_path('../../../../supereqonomize', __dir__)

  def start(fixture = 'acceptance.eqz', driver: false, initial_window: nil, today: nil)
    @executable = File.expand_path(ENV.fetch('SUPEREQONOMIZE_BIN', EXECUTABLE))
    raise "Build the application first. Executable not found: #{@executable}" unless File.executable?(@executable)
    raise 'Run Cucumber under xvfb-run to provide an X11 display.' if !driver && ENV['DISPLAY'].to_s.empty?

    @profile = Dir.mktmpdir('supereqonomize-acceptance-')
    @log = File.join(@profile, 'application.log')
    @document = File.join(@profile, File.basename(fixture))
    FileUtils.cp(File.join(FIXTURES, fixture), @document)
    @initial_window = initial_window
    @environment = profile_environment(today || Date.today)
    if today
      contents = File.read(@document).gsub('{{today}}', today.iso8601).gsub('{{day}}', today.day.to_s)
      File.write(@document, contents)
      @environment['TZ'] = 'UTC'
    end
    @driver = driver
    if driver
      raise 'Build the acceptance driver first (see README.md).' unless File.file?(File.join(DRIVER, 'generic/libbudgetdriver.so'))

      @environment.merge!('QT_QPA_PLATFORM' => 'offscreen', 'QT_PLUGIN_PATH' => DRIVER)
    end
    launch
  end

  def press(shortcut)
    return command('key', shortcut) if @driver

    run_xdotool('windowfocus', @window)
    run_xdotool('key', '--clearmodifiers', shortcut)
  end

  def window_title
    command('inspect')['title'].to_s
  end

  def write_statement(contents)
    path = File.join(@profile, "statement.csv")
    File.write(path, contents + "\n")
    path
  end

  def choose_action(label)
    command('action', label)
  end

  def type_text(text)
    command('type', text)
  end

  def wait_for_window(title)
    wait_for(title) { window_title.start_with?(title) }
  end

  def wait_for_document
    wait_for_window(File.basename(@document))
  end

  def click(label)
    center = wait_for("the #{label} control") { command('inspect').fetch('controls')[label] }
    command('click', *center)
  end

  def fill_expense(description, amount)
    press('ctrl+e')
    wait_for('the New Expense dialog') { window_title.start_with?('New Expense') }
    press('ctrl+a')
    command('type', description)
    press('Tab')
    press('ctrl+a')
    command('type', amount)
  end

  def close_expense_dialog(button)
    click(button)
    wait_for('the New Expense dialog to close') { window_title.start_with?(File.basename(@document)) }
  end

  def save
    previous_contents = File.binread(@document)
    press('ctrl+s')
    wait_for('the budget to be saved') { File.binread(@document) != previous_contents }
  end

  def reopen
    press('ctrl+q')
    expect_successful_exit
    launch
  end

  def view_rows(tab, heading, &condition)
    click(tab)
    table_rows(heading, &condition)
  end

  def table_rows(heading)
    wait_for("the #{heading} table") do
      table = command('inspect').fetch('tables').find { |item| item.fetch('headers').include?(heading) }
      next unless table

      headers = table.fetch('headers')
      rows = table.fetch('rows').map { |cells| headers.zip(cells).to_h }
      rows if !block_given? || yield(rows)
    end
  end

  def screenshot(filename, target: @window)
    path = File.join(@profile, filename)
    if @driver
      raise 'Screenshot capture failed' unless command('screenshot', path)['ok']
      return path
    end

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
    @io&.close
    FileUtils.remove_entry(@profile) if @profile
  end

  private

  def command(*args)
    @io.puts(JSON.generate(args))
    fail_with_log("Driver timed out on #{args.first}") unless IO.select([@io], nil, nil, TIMEOUT_SECONDS)
    line = @io.gets
    fail_with_log('Driver disconnected') unless line
    reply = JSON.parse(line)
    fail_with_log(reply['error']) if reply['error']
    reply
  rescue Errno::EPIPE
    fail_with_log("Driver disconnected during #{args.first}")
  end

  def launch
    @status = nil
    if @driver
      @io&.close
      @io = IO.popen(@environment, [@executable, '-plugin', 'budgetdriver', @document], 'r+', err: [@log, 'a'])
      @pid = @io.pid
      wait_for_window(@initial_window || File.basename(@document))
    else
      @pid = Process.spawn(@environment, @executable, @document, out: [@log, 'a'], err: [:child, :out])
      title = "^#{Regexp.escape(File.basename(@document))}"
      @window = wait_for('the test document window') do
        fail_with_log("The application exited before opening the document (#{@status}).") if exit_status
        find_window(title)
      end
    end
  end

  def find_window(title)
    output, _, status = Open3.capture3('xdotool', 'search', '--all', '--onlyvisible',
                                      '--pid', @pid.to_s, '--name', title)
    output.lines.first&.strip if status.success?
  end

  def profile_environment(date)
    config_dir = File.join(@profile, 'config', 'Eqonomize')
    runtime_dir = File.join(@profile, 'runtime')
    FileUtils.mkdir_p(config_dir)
    Dir.mkdir(runtime_dir, 0o700)

    # Keep background update checks from interrupting the test window.
    today = date.iso8601
    File.write(File.join(config_dir, 'eqonomize.conf'), <<~INI)
      [GeneralOptions]
      language=en
      scheduleConfirmationTime=00:00:00
      lastVersionCheck=#{today}
      lastExchangeRatesUpdateTry=#{today}
    INI

    {
      'QT_QPA_PLATFORM' => 'xcb',
      'SESSION_MANAGER' => nil,
      'WAYLAND_DISPLAY' => nil,
      'XDG_SESSION_TYPE' => 'x11',
      'LC_ALL' => 'C.UTF-8',
      'LANGUAGE' => 'en',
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
