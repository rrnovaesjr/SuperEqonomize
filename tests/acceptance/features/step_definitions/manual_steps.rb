Given('the project version is defined in the VERSION file') do
  @project_version = File.read(File.expand_path('../../../../VERSION', __dir__)).strip
  raise 'VERSION is empty' if @project_version.empty?
end

When("I read the heading on the manual's title page") do
  page = File.read(File.expand_path('../../../../build/doc/html/C/index.html', __dir__))
  heading = page[%r{<h1\b[^>]*>(.*?)</h1>}m, 1]
  raise 'Manual title page has no heading' unless heading

  @manual_heading = heading.gsub(/<[^>]+>/, '').strip
end

Then('the manual version should match the project version') do
  version = @manual_heading[/Manual v(\S+)\z/, 1]
  raise "Missing version in manual heading: #{@manual_heading}" unless version
  raise "Expected #{@project_version} from VERSION, but the manual displays #{version}" unless version == @project_version
end
