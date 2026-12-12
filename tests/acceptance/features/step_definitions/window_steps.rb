Given('the application has opened a test document') do
  @application = DesktopApplication.new
  @application.start
end

When('I send the {string} shortcut to the window') do |shortcut|
  attach(@application.screenshot('before-shortcut.png'), 'image/png', 'before-shortcut.png')
  @application.press(shortcut)
end

Then('the application exits successfully') do
  @application.expect_successful_exit
end

After do |scenario|
  if scenario.failed? && (log_path = @application&.log_path)
    attach(log_path, 'text/plain', 'application.log')
    begin
      screenshot = @application.screenshot('failure.png', target: 'root')
      attach(screenshot, 'image/png', 'failure.png')
    rescue RuntimeError, SystemCallError => error
      log(error.message)
    end
  end
ensure
  @application&.close
end
