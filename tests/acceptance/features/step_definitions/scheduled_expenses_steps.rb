Given('Checking holds EUR 100.00 and a monthly Internet expense of EUR 25.00 is due today in Utilities') do
  today = Time.now.utc.to_date
  @due_date = today.strftime('%-d %b %Y')
  @application = DesktopApplication.new
  @application.start('Schedule.eqz', driver: true, today: today, initial_window: 'Confirm Schedule')
  due = @application.table_rows('Amount')
  unless due.size == 1 && due.first.values_at('Date', 'Description', 'Type') == [@due_date, 'Internet', 'Expense']
    raise "Unexpected schedule: #{due.inspect}"
  end
  expect_amount(due.first.fetch('Amount'), 'EUR 25.00', 'Due expense')
end

When('I confirm the due Internet expense') do
  @application.click('OK')
  @application.wait_for_document
end

Then("exactly one Internet expense is posted to Utilities for today's date") do
  rows = expenses_named('Internet', wait_for_posting: true)
  unless rows.size == 1 && rows.first.values_at('Date', 'Category', 'From Account') == [@due_date, 'Utilities', 'Checking']
    raise "Unexpected posted expenses: #{rows.inspect}"
  end
  expect_amount(rows.first.fetch('Cost'), 'EUR 25.00', 'Internet')
end
